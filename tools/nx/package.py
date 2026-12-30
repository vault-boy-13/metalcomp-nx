"""Link and inspect the actual libnx ELF and NRO for the diagnostic game boot."""
from __future__ import annotations

from pathlib import Path
import re

from gc_input.identify import ROOT, file_sha256
from nx.adapt import SOURCE, hle_map, locked_sources, update
from nx.artifact import PH, elf_header, extent, linked_nro
from nx.manifest import digest, file_stamp, git_identity
from nx.repro import key_for, run, write_json
from nx.runtime_adapt import RUNTIME_FILES, prepare_runtime
from nx.dsp_adapt import DSP_FILES, prepare_dsp
from nx.gx_adapt import GX_FILES, prepare_gx
from nx.shader_adapt import prepare_shaders
from nx.identity import generate as generate_identity, verify_assets

VERSION = "0.0.1-diag"
PLATFORM = ("boot.c", "memory.c", "mmio.c", "main.c", "fiber.c", "fiber_a64.S", "continuation_test.c", "gx_backend.c", "gx_vertex.c", "pad.c", "audio.c", "movie_pcm.c")
PINNED_RUNTIME = ("tools/nx/adapt.py", "tools/nx/runtime_adapt.py", "tools/nx/build.py", "tools/nx/run_emulator.ps1",
                  "tools/nx/package.py", "tools/nx/identity.py", "tools/nx/dsp_adapt.py", "tools/nx/gx_adapt.py", "tools/nx/shader_adapt.py", "tools/nx/card_adapt.py", "tools/nx/repro.py", "tools/nx/artifact.py",
                  "tools/nx/manifest.py", "tools/gc_input/identify.py", "tools/host_baseline.py",
                  "tools/host_sources.py", "tools/host_codegen.py", "tools/host-dependencies.lock.json")


def pin_header(work: Path, verified: dict, tag: str) -> None:
    def hash_bytes(name, hex):
        return "static const u8 " + name + "[32] = {" + ", ".join(f"0x{x:02x}" for x in bytes.fromhex(hex)) + "};"
    dol = verified["dol"]
    update(work / "runtime/boot_pin.h", "\n".join((
        "#pragma once",
        f'#define NX_VERSION "{VERSION}"',
        f'#define NX_BUILD_TAG "{tag}"',
        f'#define NX_PIN_GAME "{verified["gameId"]}"',
        f'#define NX_PIN_REV {verified["revision"]}u',
        f'#define NX_PIN_DISC {verified["discNumber"]}u',
        f'#define NX_PIN_ISO_BYTES {verified["bytes"]}ull',
        f'#define NX_PIN_DOL_OFF 0x{dol["offset"]:08X}u',
        f'#define NX_PIN_DOL_BYTES 0x{dol["bytes"]:08X}u',
        f'#define NX_PIN_ENTRY 0x{dol["entry"]:08X}u',
        # Exact FST-derived interval verified by tools/probe_loader.py for the pinned full ISO.
        "#define NX_PIN_REL_OFF 0x2A460000u",
        "#define NX_PIN_REL_LEN 0x418u",
        hash_bytes("nx_pin_iso_hash", verified["sha256"]),
        hash_bytes("nx_pin_dol_hash", dol["sha256"]),
        "",
    )))


def parse_loads(data):
    h = elf_header(data, 3)
    if h[9] != PH.size or not 1 <= h[10] <= 16:
        raise ValueError("Invalid native AArch64 link program headers")
    headers = list(PH.iter_unpack(extent(data, h[5], h[10] * PH.size)))
    if any(row[0] == 3 for row in headers):
        raise ValueError("ELF PT_INTERP is incompatible with native Horizon")
    programs = [p for p in headers if p[0] == 1]
    if [p[1] for p in programs] != [5, 4, 6] or any(p[5] > p[6] for p in programs):
        raise ValueError("Expected three sane RX/R/RW segments")
    return h[4], [(p[2], p[3], p[5], p[6]) for p in programs]


def map_loads(work, sdk, link_map, compulsory):
    def admitted(raw):
        if raw.startswith(("\\\\", "//")):
            raise ValueError("UNC link input refused")
        p = (work / raw).resolve(strict=True)
        if not (p.is_relative_to(work) or p.is_relative_to(sdk)):
            raise ValueError(f"Unknown link input {p}")
        return p
    map_text = link_map.read_text(encoding="utf-8")
    inputs = {admitted(n) for n in re.findall(r"^LOAD[ \t]+(.+)$", map_text, re.M)
              if n != "linker stubs"}
    archives = {p.name for p in inputs if p.suffix.lower() == ".a"}
    if not compulsory <= inputs or not {"libnx.a","libdeko3d.a"} <= archives or not archives <= {
        "libc.a", "libm.a", "libgcc.a", "libnx.a", "libdeko3d.a", "libstdc++.a", "libsupc++.a", "libsysbase.a", "libnosys.a", "libgcc_eh.a",
    }:
        raise ValueError(f"Incorrect final link graph, archives={sorted(archives)}")
    output = re.findall(r"^OUTPUT\((.+)[ \t]+elf64-littleaarch64\)\s*$", map_text, re.M)
    if len(output) != 1 or (work / output[0]).resolve() != work / "metalcomp-nx.elf":
        raise ValueError(f"Unexpected link map OUTPUT: {output}")
    if not re.search(r"(?m)^\s+0x[0-9a-f]+\s+f_80003154\s*$", map_text):
        raise ValueError("Map does not link the real PowerPC entry")
    return inputs


def package(report, roots, files, logs, env, compiler, tools, fp, flags, core, jobs, verified):
    from nx.build import compile_units, read_lock
    work, sdk = roots["work"], roots["sdk"]
    pinned = locked_sources(read_lock(), (*RUNTIME_FILES,*DSP_FILES,*GX_FILES))
    hles = hle_map(work / "generated")
    sources, status = prepare_runtime(work, pinned, hles)
    sources.append(prepare_dsp(work, pinned))
    sources.extend(prepare_gx(work,pinned))
    for n, p in pinned.items():
        report["pinnedFiles"][n] = file_sha256(p)
    for p in ([ROOT / n for n in PINNED_RUNTIME] +
              [SOURCE / n for n in PLATFORM + ("gx_draw.h", "gx_draw.inc", "gx_copy.h", "gx_indirect.h", "gx_xfb_scanout.inc", "nx_timebase.h", "audio_fifo.h", "dsp_mailbox.h", "nx.h", "nx_host.h", "fiber.h", "ppc_layout.inc", "ppc_memory.inc")]):
        files[key_for(roots, p)] = file_stamp(p, "source")
    report["shaders"] = prepare_shaders(work,roots,files,logs,env)
    source_identity = git_identity(ROOT, files)
    build_tag = digest({"input": report["input"], "generator": report["generated"]["digest"],
                        "source": source_identity, "toolchain": fp, "runtime": report["pinnedFiles"]})
    pin_header(work, verified, build_tag[:20])
    runtime = compile_units(roots, env, compiler, fp, [*sources, *(SOURCE / n for n in PLATFORM)], flags, jobs)
    report["compile"].extend(r for _, r, _ in runtime)
    report["source"] = source_identity
    report["bootSpecSha256"] = build_tag
    report["bootStages"] = {
        "route": "raw GameCube ISO -> checked DOL/MEM1 -> BootInfo/FST/bi2 -> actual registered guest __start",
        "entry": "0x80003154",
        "arm64AppExecution": "NOT RUN",
        "arm64GuestExecution": "NOT RUN",
        "physicalSwitch": "NOT AUTHORIZED; NOT CONTACTED",
        "rendering": "native deko3d EFB/XFB and TEV draw; qualification pending",
        "appMode": "full-memory hbmenu via installed title",
        "sdNro": "sdmc:/switch/metalcomp-nx/metalcomp-nx.nro",
        "sdDisc": "sdmc:/switch/metalcomp-nx/game/game.iso",
        "sdLog": "sdmc:/switch/metalcomp-nx/logs/last-boot.log",
        "hle": status,
    }
    exe = ".exe" if str(compiler).endswith(".exe") else ""
    elf2nro, nacptool = (sdk / f"tools/bin/{name}{exe}" for name in ("elf2nro", "nacptool"))
    for p in (elf2nro, nacptool):
        files[key_for(roots, p)] = file_stamp(p, "tool")

    elf, link_map, nro, nacp = (work / ("metalcomp-nx." + ext) for ext in ("elf", "map", "nro", "nacp"))
    objects = [work / "guest.aarch64.rel.o", *(obj for obj, _, _ in runtime)]
    # Retain exact original AOT implementations beside their selected per-service HLE entries.
    args = ["-mcpu=cortex-a57", "-mtp=soft", "-fPIE",
            "-specs=" + (sdk / "libnx/switch.specs").as_posix(), "-Wl,-Map,metalcomp-nx.map,--no-undefined",
            "-o", "metalcomp-nx.elf", *(p.relative_to(work).as_posix() for p in objects),
            "-L" + (sdk / "libnx/lib").as_posix(), "-Wl,--start-group", "-ldeko3d", "-lstdc++", "-lnx", "-lm", "-Wl,--end-group",
            *(f"-Wl,--undefined=f_{addr:08X}_orig" for addr in sorted(hles.values()))]
    rsp = work / "link.rsp"
    update(rsp, "\n".join('"' + a + '"' for a in args) + "\n")
    link_logs = []
    run(roots, link_logs, [compiler, "@" + rsp.as_posix()], env, timeout=300)
    linked = run(roots, link_logs, [tools["nm"], "--defined-only", "--extern-only", "-P", elf], env)
    known = {words[0]: int(words[2], 16) for line in linked.splitlines()
             if len(words := line.split()) >= 3}
    anchors = {"_start", "main", "f_80003154", "f_800032B0", "nx_load_disc", "nx_load_guest_ram",
               "nx_start_guest", "nx_fiber_swap", "g_ppc_funcs", "g_ppc_func_count", "appletMainLoop"}
    for names in (anchors, set(hles), {f"f_{addr:08X}_orig" for addr in hles.values()}):
        if missing := names - known.keys():
            raise ValueError(f"Final ELF lacks native game/platform symbols: {sorted(missing)}")
    count = sum(bool(re.fullmatch(r"f_[0-9A-F]{8}", n)) for n in known)
    if count != report["generated"]["entries"]:
        raise ValueError(f"Final ELF contains {count} game functions")
    undefined = run(roots, link_logs, [tools["nm"], "-u", elf], env)
    if undefined:
        raise ValueError(f"Final local ELF contains unclosed external symbols: {undefined}")
    if any(n.startswith(("D3D", "vkCreate", "wgl", "glX", "__imp_")) for n in known):
        raise ValueError("Foreign graphics/platform dependency linked")
    elf_readout = run(roots, link_logs, [tools["readelf"], "-h", "-l", "-n", "-d", elf], env)
    if "NEEDED" in elf_readout:
        raise ValueError("ELF has an external shared object dependency")
    ids = re.findall(r"Build ID: ([0-9a-f]{40})", elf_readout)
    if len(ids) != 1:
        raise ValueError("Expected exactly one SHA-1 ELF build ID")
    image = elf.read_bytes()
    native_entry, loads = parse_loads(image)
    if native_entry != known["_start"]:
        raise ValueError("ELF launch entry is not libnx _start")
    inputs = map_loads(work, sdk, link_map, set(objects))
    icon, nacp, report["identity"] = generate_identity(verified,work,roots,link_logs,env,VERSION,nacptool)
    run(roots, link_logs, [elf2nro, elf, nro, f"--icon={icon.as_posix()}", f"--nacp={nacp.as_posix()}"], env)
    verify_assets(nro,icon,nacp)
    linked_nro(image, nro.read_bytes(), bytes.fromhex(ids[0]), loads)
    update(work / "logs/final-symbols.txt", linked + "\n")
    update(work / "logs/final-readelf.txt", elf_readout + "\n")
    boot_sections = []
    for name in ("main", "nx_start_guest", "do_guest", "f_80003154", "nx_mmio_read64", "nx_mmio_write64"):
        view = run(roots, link_logs, [tools["objdump"], "-d", "--disassemble=" + name, elf], env)
        if f"<{name}>:" not in view:
            raise ValueError(f"Missing native call witness: {name}")
        boot_sections.append(view)
    if not re.search(r"\bblr\s+x\d+", boot_sections[2]):
        raise ValueError("Guest continuation lacks the indirect native entry call")
    write_json(work / "link-commands.json", [{k: v for k, v in row.items() if k != "log"} for row in link_logs])
    update(work / "logs/boot-link-witness.txt", "\n\n".join(boot_sections) + "\n")
    report.update(stage="diagnostic-nro", files=files,
                  link={"commands": [c["args"] for c in link_logs], "arm64BuildId": ids[0],
                        "horizonEntry": native_entry, "guestEntries": count, "origEntries": len(hles),
                        "undefined": [], "anchors": {n: known[n] for n in sorted(anchors)},
                        "inputs": {key_for(roots, p): file_stamp(p, "link") for p in sorted(inputs)},
                        "matchedNroElfSegments": True, "renderer": "native deko3d GX EFB/XFB"},
                  artifacts={p.name: file_stamp(p, p.suffix[1:]) for p in (elf, link_map, nro, nacp, icon)})
    print(f"Verified real libnx PIE and NRO: {count} AArch64 guest functions, no undefined symbols", flush=True)
    print(f"{nro} / {nro.stat().st_size} bytes / sha256 {report['artifacts'][nro.name]['sha256']}", flush=True)
