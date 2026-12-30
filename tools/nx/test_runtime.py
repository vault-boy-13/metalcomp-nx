"""Run the targeted NX helper and real ISO boot-loader checks as native Windows fixtures."""
from __future__ import annotations

import argparse
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from gc_input.identify import ROOT, inside
from host_msvc import detect, SUBPROCESS_FLAGS
from host_sources import preflight, read_lock
from nx.adapt import SOURCE, replace, update
from nx.build import WORK

TESTS = ROOT / "tests/nx"


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--disc", type=Path, help="optionally run the actual owned image through the NX loader")
    p.add_argument("--clang", type=Path, default=Path("C:/Program Files/LLVM/bin/clang.exe"))
    args = p.parse_args()
    preflight()
    slot = inside(WORK / "host-probe", WORK)
    slot.mkdir(exist_ok=True, parents=True)
    locked = read_lock()
    _, _, env, _ = detect(locked["windows"])
    env.update(TMP=str(slot), TEMP=str(slot))
    # Win64's CRT already declares the one MSVC alias. This change is fixture-only.
    txt = (SOURCE / "ppc_memory.inc").read_text(encoding="utf-8")
    alias = "PPC_INLINE u32 _byteswap_ulong(u32 v) { return ppc_bswap32(v); }"
    update(slot / "ppc_memory.inc", replace(txt, alias, "/* Win64 CRT already provides this alias. */"))
    for name in ("ppc.h", "rt.h", "boot_pin.h", "host.c"):
        update(slot / name, (WORK / "runtime" / name).read_bytes())
    for name in ("dsp.c", "dsp.h", "licensed_rom.inc"):
        update(slot / "dsp" / name, (WORK / "runtime/dsp" / name).read_bytes())
    for name in ("gx_fifo.c","gx_tex.c","gx_internal.h"):
        update(slot / "gx" / name, (WORK / "runtime/gx" / name).read_bytes())
    # Extract the exact f_800032B0 C body without bringing in unrelated untranslated fixtures.
    chunk = (WORK / "generated/ppc_funcs_000.c").read_text(encoding="utf-8")
    a = chunk.index("void f_800032B0(")
    b = chunk.index("\n}\n", a) + 3
    update(slot / "register_witness.c", '#include "ppc_funcs.h"\n' + chunk[a:b] + "\n")
    for mode in ("O0", "O2"):
        executable = slot / f"nx-runtime-{mode}.exe"
        args_cc = [args.clang, "--target=x86_64-pc-windows-msvc", "-std=gnu17", "-" + mode,
                   "-fno-fast-math", "-ffp-contract=off", "-fwrapv", "-DMETALCOMP_HOST_TEST", "-D_CRT_SECURE_NO_WARNINGS",
                   "-I", slot, "-I", WORK / "generated", "-I", SOURCE,
                   "-I", TESTS, *[SOURCE / n for n in ("memory.c", "mmio.c", "boot.c")],
                   slot / "host.c", slot / "dsp/dsp.c", slot / "gx/gx_fifo.c", slot / "gx/gx_tex.c", slot / "register_witness.c", TESTS / "runtime_probe.c",
                   "-o", executable, "-lbcrypt"]
        cc = subprocess.run(list(map(str, args_cc)), cwd=slot, env=env, timeout=180,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=SUBPROCESS_FLAGS)
        update(slot / f"{mode}-compile.log", cc.stdout)
        if cc.returncode:
            raise SystemExit(cc.stdout.decode("utf-8", "replace"))
        argv = [str(executable)]
        if args.disc and mode == "O2":
            argv += [str((ROOT / args.disc).resolve(strict=True))]
        proc = subprocess.run(argv, cwd=slot, env=env, timeout=180,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=SUBPROCESS_FLAGS)
        update(slot / f"{mode}.log", proc.stdout)
        print(f"{mode}:\n{proc.stdout.decode('utf-8', 'replace')}", flush=True)
        if proc.returncode:
            raise SystemExit(proc.returncode)


if __name__ == "__main__":
    main()
