"""Pin and report the installed native VC/SDK; do not install anything."""
from __future__ import annotations

import os
from pathlib import Path
import platform
import struct
import subprocess
import sys

from gc_input.identify import file_sha256

BELOW_NORMAL_PRIORITY_CLASS = 0x4000
CREATE_NO_WINDOW = 0x08000000
SUBPROCESS_FLAGS = BELOW_NORMAL_PRIORITY_CLASS | CREATE_NO_WINDOW


def probe(args, env=None) -> bytes:
    return subprocess.check_output(args, timeout=60, stderr=subprocess.STDOUT, env=env,
                                   creationflags=SUBPROCESS_FLAGS)


def detect(win: dict):
    if os.name != "nt" or platform.machine().lower() not in ("amd64", "x86_64") or struct.calcsize("P") != 8:
        raise ValueError("The host reference needs Windows with native 64-bit x86 Python")
    pf = Path(os.environ["ProgramFiles(x86)"])
    vswhere = pf / "Microsoft Visual Studio/Installer/vswhere.exe"
    if not vswhere.is_file():
        raise ValueError("Visual Studio discovery (vswhere.exe) is missing")
    roots = probe([str(vswhere), "-all", "-products", "*", "-property", "installationPath"]).decode("utf-8-sig").splitlines()
    installations = []
    for line in roots:
        root = Path(line.strip())
        cmdfile = root / "VC/Auxiliary/Build/vcvarsall.bat"
        binpath = root / "VC/Tools/MSVC" / win["toolset"] / "bin/Hostx64/x64"
        if cmdfile.is_file() and all((binpath / f"{n}.exe").is_file() for n in ("cl", "link")):
            installations.append((root, cmdfile, binpath))
    if not installations:
        raise ValueError(f"MSVC x64 toolset {win['toolset']} is absent from every registered installation")
    if len(installations) > 1:
        print("Multiple toolset matches; using the first installation reported by vswhere.", flush=True)
    root, cmdfile, binpath = installations[0]
    # Cmd's /s /c convention strips the outer quotes; the registered vcvars path is then quoted.
    # No user-provided or disc paths are interpolated in this shell invocation.
    comspec = Path(os.environ["SystemRoot"]) / "System32/cmd.exe"
    if any(c in str(cmdfile) for c in ('"', "\r", "\n", "%", "!")):
        raise ValueError("Unsupported Visual Studio installation path")
    shell = f'"{comspec}" /d /u /s /c ""{cmdfile}" x64 {win["sdk"]} -vcvars_ver={win["toolset"]} >nul && set"'
    env = {k.upper(): v for k, v in os.environ.items()
           if k.upper() not in ("CL", "_CL_", "LINK", "_LINK_", "INCLUDE", "LIB", "LIBPATH", "WINDOWSSDKVERSION", "VCTOOLSVERSION")
           and not k.upper().startswith(("VSCMD_", "__VSCMD"))}
    env["VSLANG"] = "1033"
    raw = probe(shell, env).decode("utf-16le")
    for line in raw.splitlines():
        if line.startswith("=") or "=" not in line:
            continue
        key, value = line.split("=", 1)
        env[key.upper()] = value
    expected = (win["toolset"], win["sdk"], "x64")
    actual = (env.get("VCTOOLSVERSION", "").strip("\\/"),
              env.get("WINDOWSSDKVERSION", "").strip("\\/"), env.get("VSCMD_ARG_TGT_ARCH"))
    if expected != actual:
        raise ValueError(f"vcvars selected {actual}, not pinned {expected}")
    cl, link = binpath / "cl.exe", binpath / "link.exe"
    tools = {n: file_sha256(binpath / n) for n in ("cl.exe", "c1.dll", "c1xx.dll", "c2.dll", "link.exe")}
    libraries = {}
    for n in win["libraryNames"]:
        candidates = [Path(p) / n for p in env["LIB"].split(os.pathsep) if p]
        lib = next((p for p in candidates if p.is_file()), None)
        if not lib or not lib.parent.parts[-1].lower() == "x64" or win["sdk"] not in lib.parts:
            raise ValueError(f"Missing pinned x64 Windows SDK import library {n}")
        libraries[n] = file_sha256(lib)
    # These are compiler/linker banner queries. LINK may return nonzero for its /? help.
    banners = {}
    for name in (cl, link):
        p = subprocess.run([str(name), "/?"], capture_output=True, timeout=30, env=env,
                           creationflags=SUBPROCESS_FLAGS)
        lines = (p.stdout + p.stderr).decode("mbcs", errors="replace").splitlines()
        banners[name.stem] = next((line.strip() for line in lines if "Version " in line),
                                  next((line.strip() for line in lines if line.strip()), "unavailable"))
    identity = dict(python=sys.version.split()[0], pythonSha256=file_sha256(Path(sys.executable)),
                    platform=platform.platform(), visualStudio=str(root), vcToolset=actual[0], windowsSdk=actual[1],
                    target=actual[2], tools=tools, sdkLibraries=libraries, banners=banners)
    return cl, link, env, identity
