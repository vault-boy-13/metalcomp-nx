"""M0 rehearsal (from tools/probe_nx.py): two clean, independent generated/compile-only slots."""
from __future__ import annotations

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from gc_input.identify import DOL_PATH, ROOT, ensure_dol, identify, inside
from host_baseline import disc_from
from host_codegen import GEN_INPUTS, inventory
from host_sources import preflight, read_lock, validate_entry, verify_blob
from nx.artifact import Rejection, need
from nx.manifest import (GEN_ARGS, POLICY, TARGET, code_pin, digest, file_stamp, git_identity, roots_for,
                         rooted, verify_receipt)


def run(roots: dict, logs: list, argv: list, env: dict, *, timeout: int = 480) -> str:
    work = roots["work"]
    cmd = list(map(str, argv))
    try:
        result = subprocess.run(cmd, cwd=work, env=env, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=timeout)
    except subprocess.TimeoutExpired as error:
        logs.append({"args": cmd, "status": "TIMEOUT",
                     "log": (error.stdout or b"").decode("utf-8", errors="replace")})
        write_json(work / "commands.json", logs)
        raise Rejection("COMMAND_TIMEOUT", str(argv[0]), f"timed out after {timeout} seconds") from error
    log = result.stdout.decode("utf-8", errors="replace").replace("\r", "")
    logs.append({"args": cmd, "status": result.returncode, "log": log})
    write_json(work / "commands.json", logs)
    need(result.returncode == 0, "COMMAND_FAILED", str(argv[0]), log[:2000])
    return log.strip()


def write_json(path: Path, payload: object) -> None:
    inside(path).write_text(json.dumps(payload, indent=2, ensure_ascii=True) + "\n", encoding="utf-8", newline="\n")


def key_for(roots: dict, path: Path) -> str:
    path = path.resolve()
    for name in ("work", "sdk", "python", "project"):
        root = roots[name]
        if path.is_relative_to(root):
            key = f"{name}:{path.relative_to(root).as_posix()}"
            need(rooted(roots, key) == path, "PATH_OUTSIDE_ROOT", key, "unapproved input")
            return key
    raise Rejection("PATH_OUTSIDE_ROOT", path.name, "compiler used a file outside the admitted roots")


def deps_from(path: Path, roots: dict, primary: Path, *, compiler_stdin=False) -> list[str]:
    depfile = path.read_text(encoding="utf-8").replace("\\\n", " ")
    lhs, sep, rhs = depfile.partition(":")
    need(sep and lhs.strip() == "unit.o", "COMPILE_GRAPH", "depfile", "unexpected compiler dependency target")
    # GCC make escaping permits spaces. Backslashes not escaping whitespace remain path separators.
    tokens = re.findall(r"(?:\\[ \t#]|[^ \t\r\n])+", rhs.strip())
    paths = [(roots["work"] / re.sub(r"\\([ \t#])", r"\1", t).replace("$$", "$")).resolve() for t in tokens]
    if compiler_stdin:
        paths = [p for p in paths if p.name not in {"<stdin>", "-"}]
        need(paths, "COMPILE_GRAPH", "depfile", "missing stdin includes")
    else:
        need(primary.resolve() in paths, "COMPILE_GRAPH", "depfile", "missing primary input")
    return sorted({key_for(roots, p) for p in paths if p != primary.resolve()})


def toolchain(roots, files, logs, env):
    sdk, py = roots["sdk"], Path(sys.executable).resolve()
    exe = ".exe" if os.name == "nt" else ""
    gcc = sdk / f"devkitA64/bin/{TARGET}-gcc{exe}"
    py_runtime = py.parent / f"python{sys.version_info.major}{sys.version_info.minor}.dll"
    need(os.name == "nt" and py_runtime.is_file(), "TOOLCHAIN_INCOMPATIBLE", "python",
         "M0 capture recipe requires the installed native Windows Python and its DLL")
    for p in (gcc, py, py_runtime):
        need(p.is_file(), "MISSING_DEPENDENCY", p.name, "native Python/devkitA64 tool not installed")
        files[key_for(roots, p)] = file_stamp(p, "tool")
    definitions = {"gcc": "devkita64-gcc", "libnx": "libnx", "deko3d": "deko3d",
                   "binutils": "devkita64-binutils", "uam": "uam", "newlib": "devkita64-newlib",
                   "switchTools": "switch-tools"}
    versions, packages = {"python": sys.version.split()[0]}, {}
    db = sdk / "msys2/var/lib/pacman/local"
    for kind, pkg in definitions.items():
        matches = [p for p in db.glob(pkg + "-*/desc") if p.is_file()]
        need(len(matches) == 1, "MISSING_DEPENDENCY", pkg, "expected exactly one installed package record")
        p = matches[0]
        record = p.read_text(encoding="utf-8").splitlines()
        need(record[record.index("%NAME%") + 1] == pkg, "TOOLCHAIN_INCOMPATIBLE", pkg, "package name differs")
        versions[kind] = record[record.index("%VERSION%") + 1]
        packages[kind] = key_for(roots, p)
        files[packages[kind]] = file_stamp(p, "package")

    current = run(roots, logs, [gcc, "-dumpfullversion"], env)
    need(versions["gcc"].startswith(current + "-")
         and run(roots, logs, [gcc, "-dumpmachine"], env) == TARGET,
         "TOOLCHAIN_INCOMPATIBLE", gcc.name, "compiler disagrees with SDK package/target")
    for program in ("cc1", "as", "ld", "collect2"):
        p = Path(run(roots, logs, [gcc, "-print-prog-name=" + program], env))
        need(p.is_absolute() and p.is_file(), "MISSING_DEPENDENCY", program, "GCC resolved no installed tool")
        files[key_for(roots, p)] = file_stamp(p, "tool")
    install = {"libnx/include/deko3d.h": "header", "libnx/include/switch.h": "header",
               "libnx/lib/libdeko3d.a": "archive", "libnx/lib/libnx.a": "archive",
               "libnx/switch.specs": "spec", "libnx/switch.ld": "spec",
               f"tools/bin/uam{exe}": "tool", f"tools/bin/elf2nro{exe}": "tool"}
    for rel, role in install.items():
        key = f"sdk:{rel}"
        p = rooted(roots, key)
        need(p.is_file(), "MISSING_DEPENDENCY", key, "required installed M0 toolchain file is missing")
        files[key] = file_stamp(p, role)
    return gcc, {"target": TARGET, "versions": versions, "packages": packages,
                 "compiler": key_for(roots, gcc), "python": key_for(roots, py),
                 "pythonRuntime": key_for(roots, py_runtime)}


def compile_slot(work: Path, sdk: Path, verified: dict, lock: dict, shim: str) -> dict:
    roots = roots_for(work / "manifest.json", sdk)
    env = dict(os.environ, DEVKITPRO=sdk.as_posix(), TMP=str(work), TEMP=str(work),
               LC_ALL="C", SOURCE_DATE_EPOCH="0", PYTHONUTF8="1", PYTHONHASHSEED="0")
    for var in ("CPATH", "C_INCLUDE_PATH", "CPLUS_INCLUDE_PATH", "GCC_EXEC_PREFIX",
                "COMPILER_PATH", "LIBRARY_PATH", "PYTHONHOME", "PYTHONPATH", "DEPENDENCIES_OUTPUT"):
        env.pop(var, None)
    logs, files = [], {}
    for rel in ("tools/probe_nx.py", "tools/nx/manifest.py", "tools/nx/artifact.py", "tools/nx/repro.py",
                "tools/host_codegen.py", "tools/host_sources.py", "tools/host_baseline.py", "tools/gc_input/identify.py",
                "tools/host-dependencies.lock.json"):
        files[f"project:{rel}"] = file_stamp(ROOT / rel, "lock" if rel.endswith(".json") else "source")
    gcc, tool_spec = toolchain(roots, files, logs, env)
    sources = {}
    locked = {row["path"]: row for row in lock["files"]}
    for name in (*GEN_INPUTS, "d/runtime/ppc.h"):
        row = locked[name]
        path = validate_entry(row)
        need(path.is_file(), "MISSING_DEPENDENCY", name, "verified local Route D cache required; no fetch during build")
        verify_blob(row, path.read_bytes())
        sources[name] = path
        files[key_for(roots, path)] = file_stamp(path, "codegen" if name in GEN_INPUTS else "abi")

    generated = work / "generated"
    emitter, symbols, hle = (sources[p] for p in GEN_INPUTS)
    run(roots, logs, [sys.executable, "-I", "-B", "-X", "utf8", emitter, DOL_PATH, symbols, generated,
                      "--hle", hle, "--chunk", "400"], env, timeout=180)
    gen_files, count = inventory(generated, verified["dol"]["entry"])
    tus = sorted(n for n in gen_files if n.endswith(".c"))
    gen = {"tree": "work:generated", "recipe": GEN_ARGS,
           "generatorInputs": [key_for(roots, sources[p]) for p in GEN_INPUTS],
           "files": gen_files, "digest": digest(gen_files), "entries": count, "tus": tus}
    (work / "intrinsics-probe.h").write_text(shim, encoding="ascii", newline="\n")
    flags = POLICY + ["-std=gnu17", "-Werror=implicit-function-declaration"]
    units = []
    # The smallest actual code TU + entry table. All generated files hashed; do not rebuild all 31.
    executable_tu = min((n for n in tus if n.startswith("ppc_funcs_")),
                        key=lambda n: ((generated / n).stat().st_size, n))
    for tu in sorted([executable_tu, "ppc_table.c"]):
        source = f"generated/{tu}"
        stem = Path(tu).stem
        obj, dep = stem + ".o", stem + ".d"
        run(roots, logs, [gcc, *flags, "-I", sources["d/runtime/ppc.h"].parent,
                          "-include", "intrinsics-probe.h", "-MD", "-MF", dep, "-MT", "unit.o",
                          "-c", source, "-o", obj], env)
        headers = deps_from(work / dep, roots, work / source)
        for key in headers:
            if key not in files:
                files[key] = file_stamp(rooted(roots, key), "header")
        files[f"work:{obj}"] = file_stamp(work / obj, "object")
        units.append({"tu": f"work:{source}", "object": f"work:{obj}", "flags": flags, "headers": headers})
    result = {"schemaVersion": 1, "stage": "partial_compile", "backend": "deko3d-only",
              "source": git_identity(ROOT, files), "input": code_pin(lock["disc"]),
              "toolchain": tool_spec,
              "abi": {"kind": "compile-only-diagnostic", "version": None,
                      "contract": key_for(roots, sources["d/runtime/ppc.h"])},
              "generated": gen, "files": files, "compile": units, "link": None, "shaders": []}
    result["graphSha256"] = digest(result)
    verify_receipt(result, roots, lock, disc=None, already_identified=True)
    write_json(work / "manifest.json", result)
    return result


def first_diff(left, right, path="$"):
    if type(left) is not type(right):
        return {"field": path, "a": left, "b": right}
    if isinstance(left, dict):
        for key in sorted(left.keys() | right.keys()):
            if key not in left or key not in right:
                return {"field": path + "." + key, "a": left.get(key), "b": right.get(key)}
            if result := first_diff(left[key], right[key], path + "." + key):
                return result
    elif left != right:
        if isinstance(left, list) and len(left) == len(right):
            for i, (a, b) in enumerate(zip(left, right)):
                if result := first_diff(a, b, f"{path}[{i}]"):
                    return result
        return {"field": path, "a": left, "b": right}
    return None


def rehearse(sdk: Path, disc: Path | None, shim: str) -> None:
    available = preflight()
    lock = read_lock()
    verified, dol = identify(disc_from(disc), lock["disc"])
    ensure_dol(dol, verified["dol"]["sha256"])
    base = inside(ROOT / "build/nx-m0")
    base.mkdir(exist_ok=True, parents=True)
    work_a = inside(Path(tempfile.mkdtemp(prefix="a-", dir=base)), base)
    print(f"Compile-only A: {work_a.relative_to(ROOT)}", flush=True)
    a = compile_slot(work_a, sdk.resolve(), verified, lock, shim)
    # Own temp slot only; do not delete any existing output. Keep B on discrepancy/failure.
    work_b = inside(Path(tempfile.mkdtemp(prefix="b-", dir=base)), base)
    print(f"Compile-only B: {work_b.relative_to(ROOT)}", flush=True)
    b = compile_slot(work_b, sdk.resolve(), verified, lock, shim)
    delta = first_diff({k: v for k, v in a.items() if k != "graphSha256"},
                       {k: v for k, v in b.items() if k != "graphSha256"})
    result = {"status": "FAIL" if delta else "PASS", "scope": "two-clean-partial-compile",
              "graphA": a["graphSha256"], "graphB": b["graphSha256"], "firstDiff": delta,
              "freeBytesBefore": available, "workA": work_a.relative_to(ROOT).as_posix(),
              "workB": work_b.relative_to(ROOT).as_posix(), "keptBOutputs": bool(delta),
              "windowsBuildTouched": False, "gameLink": "NOT TESTED", "armExecution": "NOT TESTED"}
    write_json(work_a / "repro.json", result)
    print(json.dumps(result), flush=True)
    if delta:
        raise Rejection("REPRO_MISMATCH", "repro", "clean slots differ; both retained")
    shutil.copyfile(work_b / "manifest.json", work_a / "manifest-b.json")
    shutil.copyfile(work_b / "commands.json", work_a / "commands-b.json")
    # Path checked at creation and again before removal. No persisted duplicate generated tree.
    shutil.rmtree(inside(work_b, base))
