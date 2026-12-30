"""Offline incremental Metalcomp NX diagnostic build (owned GM5E7D rev 0)."""
from __future__ import annotations

import argparse
from hashlib import sha256
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from gc_input.identify import DOL_PATH, ROOT, atomic_json, ensure_dol, file_sha256, identify, inside
from host_baseline import disc_from
from host_codegen import GEN_INPUTS, inventory, ENTRIES
from host_sources import preflight, read_lock
from nx.adapt import SOURCE, hle_map, locked_sources, prepare_abi, update
from nx.artifact import elf_header
from nx.manifest import POLICY, code_pin, digest, file_stamp, git_identity, rooted
from nx.repro import deps_from, key_for, run, toolchain

WORK = ROOT / "build/nx/diagnostic"
INVENTORY = "b6d23e8faacbff6b384160b2120b0a97a138e035d0e1c3e0419eb16b5f05ca29"
FLAGS = POLICY + ["-std=gnu17", "-D__SWITCH__", "-ffunction-sections", "-fdata-sections",
                  "-fno-omit-frame-pointer", "-Werror=implicit-function-declaration"]
EXE = ".exe" if os.name == "nt" else ""
HOST_PRESERVE = [
    *("build/host/" + name for name in ("metalarms.exe", "metalarms.pdb", "metalarms.map", "manifest.json")),
    "generated/host/GM5E7D-v1/manifest.json", "tools/host-dependencies.lock.json",
]


def versioned_tool(sdk: Path, name: str) -> Path:
    return sdk / f"devkitA64/bin/aarch64-none-elf-{name}{EXE}"


def host_hashes() -> dict:
    host = ROOT / "generated/host/GM5E7D-v1"
    result = {name: file_sha256(ROOT / name) for name in HOST_PRESERVE if (ROOT / name).is_file()}
    if host.is_dir():
        result.update({p.relative_to(ROOT).as_posix(): file_sha256(p)
                       for p in host.glob("ppc_*") if p.is_file()})
    return result


def read_json(path: Path) -> dict:
    return json.loads(path.read_bytes()) if path.is_file() else {}


def generate(work, roots, logs, env, pin, sources, sdk_stamp):
    out = work / "generated"
    receipt = work / "generated.json"
    by, symbols, hle = (sources[p] for p in GEN_INPUTS)
    spec = {"dol": pin["dol"]["sha256"], "generatorInputs": {k: file_sha256(sources[k]) for k in GEN_INPUTS},
            "python": sdk_stamp, "chunk": 400}
    history = read_json(receipt)
    if not history:
        run(roots, logs, [sys.executable, "-I", "-B", "-X", "utf8", by, DOL_PATH,
                          symbols, out, "--hle", hle, "--chunk", "400"], env, timeout=300)
    got, count = inventory(out, pin["dol"]["entry"])
    tus = sorted(n for n in got if n.endswith(".c"))
    if count != 12328 or len(tus) != 32 or digest(got) != INVENTORY:
        raise ValueError(f"Unexpected game inventory: {count} entries / {len(tus)} TUs / {digest(got)}")
    record = dict(spec=spec, files=got, entries=count, tus=tus, digest=digest(got))
    if history and history != record:
        raise ValueError("Stale/changed NX generator inputs or outputs; refusing to reuse this slot")
    if not history:
        atomic_json(receipt, record)
    print(f"Generated and verified: {count} entries, {len(tus)} game C units", flush=True)
    return record


def compile_one(roots, env, compiler, fingerprint, source, flags, derived=None):
    work = roots["work"]
    stem = source.stem
    obj, dep, side = (inside(work / "obj" / f"{stem}.{suffix}", work) for suffix in ("o", "d", "json"))
    original = file_sha256(source)
    variant = sha256(derived).hexdigest() if derived is not None else None
    history = read_json(side)
    if history and obj.is_file() and history["source"] == original and history["flags"] == flags \
            and history["compiler"] == fingerprint and history["object"] == file_sha256(obj) \
            and history.get("sourceOverlay") == variant:
        current = {name: file_sha256(rooted(roots, name)) for name in history["headers"]
                   if rooted(roots, name).is_file()}
        if current == history["headers"]:
            return obj, history, False
    import subprocess
    tmp, dtmp = obj.with_suffix(".tmp.o"), dep.with_suffix(".tmp.d")
    inputs = [source] if derived is None else ["-x", "c", "-"]
    args = [compiler, *flags, "-MD", "-MF", dtmp, "-MT", "unit.o", "-c", *inputs, "-o", tmp]
    started = time.monotonic()
    p = subprocess.run(list(map(str, args)), env=env, cwd=work, input=derived, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, timeout=900)
    log = work / "logs" / f"{stem}.log"
    update(log, p.stdout)
    if p.returncode:
        last = p.stdout.decode("utf-8", "replace")
        raise ValueError(f"{source.name} compile failed ({p.returncode}); see {log}:\n{last[-5000:]}")
    headers = {dep_key: file_sha256(rooted(roots, dep_key)) for dep_key in deps_from(dtmp, roots, source, compiler_stdin=derived is not None)}
    if source.suffix == ".c" and source.name not in {"fiber.c", "charge.c"}:
        # The handful of platform-only TUs may not include PPCContext; game and D always do.
        if (source.parent.name in {"generated", "runtime"} and
                f"work:runtime/ppc.h" not in headers):
            raise ValueError(f"Mismatched PPC ABI dependency in {source.name}")
    with tmp.open("rb") as stream:
        elf_header(stream.read(64), 1)
    if file_sha256(source) != original:
        raise ValueError(f"Source changed while compiling {source.name}")
    tmp.replace(obj)
    dtmp.replace(dep)
    result = {"input": key_for(roots, source), "source": original, "object": file_sha256(obj),
              "bytes": obj.stat().st_size, "flags": flags, "headers": headers,
              "compiler": fingerprint, "seconds": round(time.monotonic() - started, 3),
              "command": list(map(str, args))}
    if variant is not None:
        result["sourceOverlay"] = variant
    atomic_json(side, result)
    return obj, result, True


def compile_units(roots, env, compiler, fingerprint, units, flags, jobs, overlays=None):
    def one(src):
        selected = flags if src.suffix != ".S" else [f for f in flags if not f.startswith("-std=")]
        result = compile_one(roots, env, compiler, fingerprint, src, selected, (overlays or {}).get(src))
        print(f"{'ARM64' if result[2] else 'reuse'} {src.name}", flush=True)
        return result
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        return list(pool.map(one, units))


def classify_external(name: str) -> str:
    if name.startswith("hle_"):
        title = name[4:]
        for prefix, owner in (("DVD", "disc/DVD"), ("CARD", "memory card"), ("PAD", "controller"),
                              ("Pad_", "controller"), ("Bink", "FMV")):
            if title.startswith(prefix):
                return owner
        if "Thread" in title or "Scheduler" in title:
            return "guest scheduler"
        return "guest OS/HLE"
    if (name.startswith("mmio_") or name.startswith("nx_mmio_") or name == "nx_bus_fault"
            or re.fullmatch(r"(ld|st)(8|16|32|64)", name)):
        return "memory/MMIO device boundary"
    if name == "ppc_timebase":
        return "monotonic guest timebase"
    if name.startswith("ppc_") or name in {"g_fast", "g_mem", "g_gqr_scale", "g_poll_countdown"}:
        return "Gekko runtime"
    if name in {"nx_checkpoint", "nx_fail", "nx_load_object_trace", "nx_note_bink_video_clear", "nx_lp_active", "nx_lp_end", "nx_monotonic_ticks", "nx_lp_bink_enter", "nx_lp_bink_leave",
                "nx_movie_pcm_mix", "nx_movie_pcm_bink", "nx_movie_pcm_voice_stop", "nx_movie_pcm_epoch", "nx_qa_pad_epoch", "nx_qa_pad_consumed"}:
        return "platform diagnostics"
    return "C runtime/compiler" if name.startswith("__") or name in {
        "calloc", "free", "abort", "memcpy", "memset", "memmove", "sqrt", "nearbyint", "fma",
        "fmaf", "sqrtf", "fclose", "fopen", "fread", "fprintf", "fseek", "stderr",
    } else "unclassified"


def partial_link(roots, tools, env, work, units, generation):
    objects = [r[0] for r in units]
    partial = work / "guest.aarch64.rel.o"
    commands = []
    stamp = {"linker": file_sha256(tools["ld"]), "objects": [r[1]["object"] for r in units]}
    partial_cache = work / "partial-cache.json"
    previous = read_json(partial_cache)
    if not partial.is_file() or previous != {"spec": stamp, "sha256": file_sha256(partial)}:
        tmp = partial.with_suffix(".tmp.o")
        run(roots, commands, [tools["ld"], "-r", "-o", tmp, *objects], env, timeout=300)
        with tmp.open("rb") as stream:
            elf_header(stream.read(64), 1)
        tmp.replace(partial)
        atomic_json(partial_cache, {"spec": stamp, "sha256": file_sha256(partial)})
    defined = run(roots, commands, [tools["nm"], "--defined-only", "--extern-only", "-P", partial], env)
    symbol_names = [line.split()[0] for line in defined.splitlines() if line.strip()]
    names = set(symbol_names)
    expected = {"f_" + item[0].decode("ascii") for item in
                ENTRIES.findall((work / "generated/ppc_table.c").read_bytes())}
    actual = {name for name in names if re.fullmatch(r"f_[0-9A-F]{8}", name)}
    hles = hle_map(work / "generated")
    originals = {name for name in names if re.fullmatch(r"f_[0-9A-F]{8}_orig", name)}
    if (actual != expected or len(symbol_names) != len(names)
            or originals != {f"f_{ea:08X}_orig" for ea in hles.values()}
            or not {"g_ppc_funcs", "g_ppc_func_count", "f_80003154", "f_800032B0"} <= names):
        raise ValueError("AArch64 partial-link table/entry/HLE definitions differ from generated inventory")
    undefined = run(roots, commands, [tools["nm"], "--undefined-only", "-P", partial], env)
    external = {line.split()[0]: classify_external(line.split()[0])
                for line in undefined.splitlines() if line.strip()}
    if set(n for n in external if n.startswith("hle_")) != hles.keys():
        raise ValueError("Partial-link HLE requirements do not match Route D wrappers")
    if any(v == "unclassified" for v in external.values()):
        raise ValueError(f"Unclassified external dependencies: {[n for n, v in external.items() if v == 'unclassified']}")
    update(work / "logs/partial-symbols.txt", defined + "\n\nExternal:\n" + undefined + "\n")
    print(f"Partial AArch64 link: {len(actual)} entries, {len(originals)} originals, {len(external)} classified externals",
          flush=True)
    return {"artifact": file_stamp(partial, "object"), "entries": len(actual), "orig": len(originals),
            "hle": {n: f"0x{ea:08X}" for n, ea in hles.items()}, "external": external,
            "commands": [c["args"] for c in commands]}


def build(args):
    free = preflight()
    sdk = args.devkitpro.resolve(strict=True)
    root = inside(WORK)
    root.mkdir(exist_ok=True, parents=True)
    work = inside(root, ROOT / "build/nx")
    for p in ("obj", "logs", "tmp"):
        inside(work / p, work).mkdir(exist_ok=True)
    roots = {"project": ROOT, "work": work, "sdk": sdk,
             "python": Path(sys.executable).resolve().parent}
    if sdk.is_relative_to(ROOT):
        raise ValueError("SDK must be the installed toolchain outside the checkout")
    env = dict(os.environ, DEVKITPRO=sdk.as_posix(), DEVKITA64=(sdk / "devkitA64").as_posix(),
               TMP=str(work/"tmp"), TEMP=str(work/"tmp"), LC_ALL="C", SOURCE_DATE_EPOCH="0",
               PYTHONUTF8="1", PYTHONHASHSEED="0", PYTHONDONTWRITEBYTECODE="1")
    for var in ("CPATH", "C_INCLUDE_PATH", "CPLUS_INCLUDE_PATH", "GCC_EXEC_PREFIX",
                "COMPILER_PATH", "LIBRARY_PATH", "PYTHONHOME", "PYTHONPATH", "DEPENDENCIES_OUTPUT"):
        env.pop(var, None)
    lock = read_lock()
    before = host_hashes()
    verified, dol = identify(disc_from(args.disc), lock["disc"])
    ensure_dol(dol, verified["dol"]["sha256"])
    print(f"Verified own ISO/DOL: {verified['gameId']} rev {verified['revision']} / "
          f"DOL SHA-256 {verified['dol']['sha256']}", flush=True)
    pinned = locked_sources(lock, (*GEN_INPUTS, "d/runtime/ppc.h", "d/runtime/host.c"))
    files, logs = {}, []
    compiler, tool_spec = toolchain(roots, files, logs, env)
    tools = {name: versioned_tool(sdk, name) for name in ("nm", "readelf", "objdump", "ld")}
    for p in tools.values():
        files[key_for(roots, p)] = file_stamp(p, "tool")
    fp = digest({n: x for n, x in files.items() if x["role"] in {"tool", "package"}})
    gen = generate(work, roots, logs, env, verified, pinned, files[tool_spec["python"]]["sha256"])
    _, host = prepare_abi(work, pinned)
    flags = FLAGS + ["-I", str(work/"runtime"), "-I", str(work/"generated"), "-I", str(SOURCE),
                     "-isystem", str(sdk/"libnx/include")]
    names = ([n for n in ("ppc_funcs_000.c", "ppc_funcs_029.c", "ppc_table.c")]
             if args.representative else gen["tus"])
    overlays = {}
    if not args.representative:
        from nx.qa_pad_adapt import TU as PAD_TU, prepare_qa_pad
        pad_source=work/"generated"/PAD_TU
        overlays[pad_source]=prepare_qa_pad(pad_source)
        script=ROOT/"tools/nx/qa_pad_adapt.py"
        files[key_for(roots,script)]=file_stamp(script,"source")
    bink_fill = {"enabled": False}
    if args.native_bink_fill:
        from nx.bink_adapt import TU, prepare_bink_fill
        original = work/"generated"/TU
        generated = prepare_bink_fill(original)
        overlays[original] = generated
        inputs = [ROOT/"tools/nx/bink_adapt.py", SOURCE/"bink_fill.h"]
        for p in inputs:
            files[key_for(roots, p)] = file_stamp(p, "source")
        bink_fill = {"enabled": True, "caller": "0x8030AB10", "original": file_sha256(original),
                     "compilerStdin": sha256(generated).hexdigest(),
                     "recipe": {key_for(roots, p): file_sha256(p) for p in inputs}}
    bink_convert = {"enabled": False}
    if args.native_bink_convert:
        from nx.bink_adapt import CONVERT_TU, prepare_bink_convert
        original = work/"generated"/CONVERT_TU
        generated = prepare_bink_convert(original)
        overlays[original] = generated
        inputs = [ROOT/"tools/nx/bink_adapt.py", SOURCE/"bink_convert.h"]
        for p in inputs:
            files[key_for(roots, p)] = file_stamp(p, "source")
        bink_convert = {"enabled": True, "loop": "0x803791A8", "original": file_sha256(original),
                        "compilerStdin": sha256(generated).hexdigest(),
                        "recipe": {key_for(roots, p): file_sha256(p) for p in inputs}}
    movie_pcm = {"enabled": False}
    if args.movie_pcm_probe:
        from nx.movie_pcm_adapt import WITNESSES, prepare_movie_pcm
        witnesses={}
        for name,(expected,entry,_,_) in WITNESSES.items():
            original=work/"generated"/name
            generated=prepare_movie_pcm(original,overlays.get(original))
            overlays[original]=generated
            witnesses[name]={"entry":"0x"+entry,"original":expected,
                             "compilerStdin":sha256(generated).hexdigest()}
        script=ROOT/"tools/nx/movie_pcm_adapt.py"
        files[key_for(roots,script)]=file_stamp(script,"source")
        movie_pcm={"enabled":True,"witnesses":witnesses,"recipe":file_sha256(script)}
    game = compile_units(roots, env, compiler, fp, [work/"generated"/n for n in names], flags, args.jobs, overlays)
    core = compile_units(roots, env, compiler, fp, [host], flags, 1)
    if args.representative:
        return
    partial = partial_link(roots, tools, env, work, game + core, gen)
    report = {"schema": "metalcomp-nx-diagnostic-v1", "stage": "game-partial-link",
              "freeBytesBefore": free, "input": code_pin(lock["disc"]),
              "generated": gen, "binkVideoFill": bink_fill, "binkImageMemory": bink_convert, "moviePcmProbe": movie_pcm,
              "toolchain": tool_spec,
              "pinnedFiles": {n: file_sha256(p) for n, p in pinned.items()},
              "compile": [r for _, r, _ in game + core], "partial": partial,
              "windowsBefore": before}
    if not args.compile_only:
        from nx.package import package
        package(report, roots, files, logs, env, compiler, tools, fp, flags, core, args.jobs, verified)
    after = host_hashes()
    if before != after:
        raise ValueError("Windows baseline artifacts/lock changed during this build")
    report["windowsAfter"] = after
    atomic_json(work / ("compile-manifest.json" if args.compile_only else "manifest.json"), report)
    print(f"Verified Windows baseline untouched ({len(after)} file hashes)", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disc", type=Path)
    parser.add_argument("--devkitpro", type=Path, default=Path("C:/devkitPro"))
    parser.add_argument("--jobs", type=int, default=3, choices=range(1, 5))
    parser.add_argument("--native-bink-fill", action="store_true",
                        help="optional exact Bink zero-fill for the pinned caller only")
    parser.add_argument("--native-bink-convert", action="store_true",
                        help="optional checked MEM1 inlining for one pinned image loop")
    parser.add_argument("--movie-pcm-probe",action="store_true",help="exact original movie audio mix-destination witness (QA)")
    stage = parser.add_mutually_exclusive_group()
    stage.add_argument("--representative", action="store_true")
    stage.add_argument("--compile-only", action="store_true")
    args = parser.parse_args()
    if args.representative and (args.native_bink_fill or args.native_bink_convert or args.movie_pcm_probe):
        parser.error("Bink overlays need the complete TU inventory")
    try:
        build(args)
    except (OSError, ValueError, KeyError) as error:
        parser.exit(2, f"NX build stopped: {error}\n")


if __name__ == "__main__":
    main()
