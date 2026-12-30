"""Offline compile probes. No NRO, device access, or changes to the host build."""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from gc_input.identify import ROOT, LOCK, file_sha256, inside
from host_codegen import GEN_INPUTS, OUT, inventory
from host_sources import preflight, read_lock, verify_sources

# Only for cross compilation. Leaves the original header's memory/FP assumptions intact.
SHIM = """#include <stdint.h>
#define _byteswap_ushort __builtin_bswap16
#define _byteswap_ulong __builtin_bswap32
#define _byteswap_uint64 __builtin_bswap64
static inline uint32_t _rotl(uint32_t x, unsigned n) {
    return (x << (n & 31)) | (x >> ((0u - n) & 31));
}
static inline int _BitScanReverse(unsigned long *index, uint32_t x) {
    if (!x) return 0;
    *index = 31u - __builtin_clz(x);
    return 1;
}
"""
VERT = """#version 460
layout(location=0) in vec4 position;
layout(location=1) in vec2 uv;
layout(location=0) out vec2 texcoord;
void main() { gl_Position = position; texcoord = uv; }
"""
# Stress the two lowering strategies with the same synthetic integer recurrence.
# This is deliberately not a GX combiner or a reference for its rounding.
FRAG = """#version 460
layout(location=0) in vec2 texcoord;
layout(location=0) out vec4 color;
layout(binding=0) uniform sampler2D sourceTex;
layout(std140,binding=0) uniform Params { ivec4 bias[16]; int stages; };
void main() {
    ivec4 x = ivec4(texture(sourceTex, texcoord) * 255.0 + 0.5);
    BODY
    if (x.a < 1) discard;
    color = vec4(x) / 255.0;
}
"""
STEP = "x = clamp((x * 193 + bias[I]) >> 8, ivec4(0), ivec4(255));"
# Link only. Retain the actual exports without invoking any commands on invalid handles.
LINK = """#include <deko3d.h>
#include <switch.h>
int main(void) {
    return (int)(armGetSystemTick() & 1);
}
"""
EXPORTS = ("dkShaderInitialize", "dkCmdBufDrawIndexed", "dkCmdBufCopyImageToBuffer",
           "dkCmdBufReportCounter", "dkQueueSignalFence", "dkQueueSubmitCommands")


def dksh_info(data: bytes, kind: int) -> dict:
    """Check the single-program probe envelope, not arbitrary executable code."""
    if len(data) < 24:
        raise ValueError("Short DKSH")
    magic, header, ctrl, code, offset, count = struct.unpack_from("<4s5I", data)
    if (magic != b"DKSH" or header != 24 or offset != header or count != 1
            or ctrl < offset + 24 or not code or (ctrl | code) % 256 or ctrl + code != len(data)):
        raise ValueError("Invalid DKSH envelope")
    stage, entry, gprs, _, _, scratch = struct.unpack_from("<6I", data, offset)
    if stage != kind or entry >= code:
        raise ValueError("Wrong DKSH program")
    return dict(codeBytes=code, gprs=gprs, warpScratch=scratch)


def check_elf(path: Path, expected_type: int) -> None:
    head = path.read_bytes()[:20]
    if head[:6] != b"\x7fELF\x02\x01" or struct.unpack_from("<HH", head, 16) != (expected_type, 183):
        raise ValueError(f"Unexpected ELF class, type or architecture: {path.name}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--devkitpro", type=Path, required=True)
    parser.add_argument("--m0-repro", action="store_true", help="two clean compile-only receipts; no game link")
    parser.add_argument("--disc", type=Path, help="override owned ISO/GCM for --m0-repro")
    args = parser.parse_args()
    if args.m0_repro:
        from nx.manifest import emit_error
        from nx.repro import rehearse
        try:
            rehearse(args.devkitpro, args.disc, SHIM)
        except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
            raise SystemExit(emit_error(error)) from error
        return
    if args.disc is not None:
        parser.error("--disc needs --m0-repro")
    sdk = args.devkitpro.resolve(strict=True)
    preflight()
    lock = read_lock()
    sources = verify_sources(lock)
    files, count = inventory(OUT, lock["disc"]["entry"])
    manifest = json.loads((OUT / "manifest.json").read_bytes())
    spec = manifest["spec"]
    if (files != manifest["files"] or manifest["functionCount"] != count
            or spec["disc"] != lock["disc"]["sha256"] or spec["dol"] != lock["disc"]["dolSha256"]
            or spec["inputs"] != {p: file_sha256(sources[p]) for p in GEN_INPUTS}):
        raise ValueError("Check the generated host tree and manifest first")
    root = inside(ROOT / "build/probes")
    root.mkdir(exist_ok=True, parents=True)
    work = Path(tempfile.mkdtemp(prefix="nx-", dir=root))
    print(work.relative_to(ROOT), flush=True)
    prefix = sdk / "devkitA64/bin/aarch64-none-elf-"
    cc, cxx, nm = [Path(f"{prefix}{tool}.exe") for tool in ("gcc", "g++", "nm")]
    uam = sdk / "tools/bin/uam.exe"
    nx = sdk / "libnx"
    env = dict(os.environ, DEVKITPRO=sdk.as_posix(), TMP=str(work), TEMP=str(work))
    commands = []

    def run(*cmd, reject=False):
        result = subprocess.run(cmd, cwd=work, env=env, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=600)
        log = result.stdout.decode("utf-8", errors="replace")
        commands.append(dict(args=list(map(str, cmd)), status=result.returncode, log=log))
        (work / "commands.json").write_text(json.dumps(commands, indent=2), encoding="utf-8")
        if (result.returncode != 0) != reject:
            raise RuntimeError(f"Unexpected exit {result.returncode}: {cmd[0]}\n{log[:1200]}")
        return log.replace("\r", "").strip()

    tools = [cc, cxx, nm, uam, nx / "lib/libnx.a", nx / "lib/libdeko3d.a",
             nx / "switch.specs", nx / "switch.ld", nx / "include/deko3d.h"]
    report = dict(gcc=run(cc, "-dumpfullversion"), uam=run(uam, "-v"),
                  probe=file_sha256(Path(__file__)), lock=file_sha256(LOCK),
                  tools={p.name: file_sha256(p) for p in tools}, shaders={})
    flags = ["-mcpu=cortex-a57", "-mtp=soft", "-fPIE", "-O2", "-fno-fast-math",
             "-ffp-contract=off", "-fno-strict-aliasing", "-fwrapv"]
    (work / "link.c").write_text(LINK, encoding="ascii")
    run(cc, *flags, "-D__SWITCH__", "-I", nx / "include", "-c", "link.c", "-o", "link.o")
    run(cxx, *flags, "-specs=" + str(nx / "switch.specs"), "-L", nx / "lib", "link.o",
        *("-Wl,-u," + symbol for symbol in EXPORTS), "-Wl,-Map,link.map",
        "-ldeko3d", "-lnx", "-o", "link.elf")
    check_elf(work / "link.elf", 3)
    defs = run(nm, "--defined-only", "link.elf")
    if not all(re.search(r" [Tt] " + symbol + "$", defs, re.M) for symbol in EXPORTS):
        raise ValueError("Missing deko3d definitions")
    report.update(exports=EXPORTS, link=file_sha256(work / "link.elf"))

    loop = "for (int i=0; i<min(stages,16); ++i) " + STEP.replace("I", "i")
    shaders = {"vert": VERT, "dynamic": FRAG.replace("BODY", loop)}
    for n in (1, 9, 16):
        shaders[f"fixed{n}"] = FRAG.replace("BODY", "\n".join(STEP.replace("I", str(i)) for i in range(n)))
    for name, source in shaders.items():
        stage = "vert" if name == "vert" else "frag"
        (work / name).write_text(source, encoding="ascii")
        out = work / (name + ".dksh")
        run(uam, "-s", stage, "-o", out.name, name)
        meta = dksh_info(out.read_bytes(), 0 if stage == "vert" else 1)
        report["shaders"][name] = dict(**meta, sha256=file_sha256(out))
    (work / "invalid").write_text("#version 460\n#error deliberate\n", encoding="ascii")
    error = run(uam, "-s", "frag", "-o", "invalid.dksh", "invalid", reject=True)
    if "deliberate" not in error or (work / "invalid.dksh").exists():
        raise ValueError("Invalid shader rejection was not clean")

    unit = OUT / "ppc_funcs_000.c"
    runtime = sources["d/runtime/ppc.h"].parent
    (work / "shim.h").write_text(SHIM, encoding="ascii")
    run(cc, *flags, "-std=gnu17", "-Werror=implicit-function-declaration",
        "-I", runtime, "-include", "shim.h", "-c", unit, "-o", "guest.o")
    check_elf(work / "guest.o", 1)
    symbols = run(nm, "-g", "guest.o")
    entries = re.findall(r" T f_[0-9A-F]{8}$", symbols, re.M)
    if len(entries) != 400 or re.search(r" U (_byteswap|_rotl|_BitScanReverse)", symbols):
        raise ValueError("Missing guest entries or unresolved intrinsics")
    report.update(unit=files[unit.name], entries=len(entries), guest=file_sha256(work / "guest.o"))

    receipt = json.dumps(report, indent=2)
    (work / "receipt.json").write_text(receipt, encoding="utf-8")
    print(receipt)


if __name__ == "__main__":
    main()
