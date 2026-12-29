"""Run a bounded Windows host QA scenario against the verified native reference EXE."""
from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import struct
import subprocess
import time

from gc_input.identify import ROOT, LOCK, atomic_json, identify, file_sha256, inside
from host_baseline import disc_from, work_lock
from host_sources import preflight, read_lock, verify_sources

RUNS = ROOT / "runs/host"
INPUT = re.compile(r"\d{1,5}(?:-\d{1,5})?:(?:A|B|X|Y|Z|L|R|START|UP|DOWN|LEFT|RIGHT|[SC][UDLR])\Z")
RT = re.compile(r"\[rt\] t=([\d.]+)s retraces=(\d+) fifo=(\d+) KiB dvd=(\d+) KiB pad=(\d+) "
                r"dsp=(\d+)M ciclos áudio=(\d+) quadros \(faltas (\d+)\) pico=(\d+)")
PERF = re.compile(r"\[perf\] ([\d.]+) quadros/s")
LEVEL = re.compile(r'\[fase\] (?:carregando|MA_LEVEL: trocando por) "([^"]+)" \(entrada (-?\d+)\)')
SCENE_TRACE = "80417308,804381C0"
# Exact extent on the pinned rev-0 ISO, verified from its owned FST; not a hardcoded access.
REL_RANGE = (0x2A460000, 0x2A460000 + 1048)
DVD_READ = re.compile(r"DVD: leu\s+([0-9A-Fa-f]+) bytes do disco ([0-9A-Fa-f]+) para [0-9A-Fa-f]+")


def input_script(value: str) -> str:
    if len(value) > 1600:
        raise ValueError("Scripted controller stream too long")
    for event in value.split(",") if value else ():
        if not INPUT.fullmatch(event):
            raise ValueError(f"Unrecognized controller event: {event}")
        bounds = [int(x) for x in event.split(":")[0].split("-")]
        if bounds[-1] > 31000 or (len(bounds) == 2 and bounds[0] >= bounds[1]):
            raise ValueError(f"Unbounded or empty controller event: {event}")
    return value


def file_images(path: Path) -> list[dict]:
    result = []
    for p in sorted(path.glob("*.png")):
        data = p.read_bytes()
        if len(data) < 33 or not data.startswith(b"\x89PNG\r\n\x1a\n"):
            continue
        w, h = struct.unpack_from(">2I", data, 16)
        result.append(dict(file=p.name, width=w, height=h, sha256=file_sha256(p)))
    return result


def closer(pid: int) -> bool:
    """Only close the Metal Arms window belonging to the exact process we launched."""
    user = ctypes.WinDLL("user32", use_last_error=True)
    cb_type = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    user.EnumWindows.argtypes = [cb_type, wintypes.LPARAM]
    user.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user.GetClassNameW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    user.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
    posted = False

    @cb_type
    def callback(hwnd, _):
        nonlocal posted
        owner = wintypes.DWORD()
        user.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid:
            name = ctypes.create_unicode_buffer(128)
            user.GetClassNameW(hwnd, name, 128)
            if name.value == "MetalArmsPort" and user.PostMessageW(hwnd, 0x0010, 0, 0):
                posted = True
        return 1

    user.EnumWindows(callback, 0)
    return posted


def collect(log: Path) -> dict:
    raw = log.read_text(encoding="utf-8", errors="replace")
    rt = []
    for m in RT.finditer(raw):
        t, vi, fifo, dvd, pad, dsp, audio, underruns, peak = m.groups()
        rt.append(dict(seconds=float(t), vi=int(vi), fifoKiB=int(fifo), dvdKiB=int(dvd), pad=int(pad),
                       dspCyclesM=int(dsp), aiFrames=int(audio), outputUnderrunFrames=int(underruns), audioPeak=int(peak)))
    rates = []
    for a, b in zip(rt, rt[1:]):
        dt = b["seconds"] - a["seconds"]
        if dt > 0:
            rates.append(dict(afterSeconds=a["seconds"], untilSeconds=b["seconds"], viHz=(b["vi"]-a["vi"])/dt,
                              padReadsPerSec=(b["pad"]-a["pad"])/dt, aiPcmFramesPerSec=(b["aiFrames"]-a["aiFrames"])/dt,
                              outputUnderrunFrames=b["outputUnderrunFrames"]-a["outputUnderrunFrames"]))
    lines = raw.splitlines()
    reads = [(int(m[2], 16), int(m[1], 16)) for m in DVD_READ.finditer(raw)]
    rel_reads = [(o, n) for o, n in reads if n and o < REL_RANGE[1] and REL_RANGE[0] < o + n]
    matched = lambda key: [line for line in lines if key in line]
    return dict(booted="[rt] executando __start em 80003154" in raw,
                d3dReady="[gx] Direct3D 11 pronto," in raw,
                audioReady="[audio] saída de som 32 kHz estéreo" in raw,
                nativePresentCallsPerSec=[float(m[1]) for m in PERF.finditer(raw)],
                # Upstream ignores the Present HRESULT; these are calls, not successful scans.
                framesCounting="donor heartbeat counts D3D11 Present attempts; not successful OS displays",
                rt=rt, intervalRates=rates, dvdLoggedReadCount=len(reads), relRangeReadCount=len(rel_reads),
                levels=[dict(name=m[1], entry=int(m[2]),
                                                       forced=m.group(0).startswith("[fase] MA_LEVEL")) for m in LEVEL.finditer(raw)],
                movies=matched("[bink] abrir"), card=matched("[card]")[:100],
                gxCopies=matched("[gx] cópia ")[:6], gxTrace=matched("  copy ")[:35],
                unsupported=matched("não emulado")[:30],
                faults=[x for x in lines if "FATAL:" in x or "instrução não implementada" in x or "PPC unimplemented" in x][:30],
                inputTraceLines=len(matched("[trace]")), inputTraceFirstLast=(matched("[trace]")[:2] + matched("[trace]")[-2:]))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("label", help="Short label for the isolated run")
    parser.add_argument("--disc", type=Path)
    parser.add_argument("--seconds", type=int, default=45)
    parser.add_argument("--extended-scenario", action="store_true",
                        help="allow one bounded natural intro/mission case up to 510 seconds")
    parser.add_argument("--script", default="", type=input_script)
    parser.add_argument("--level", type=int, choices=range(1, 43), help="QA-only forced initial stage; not natural campaign progression")
    parser.add_argument("--profile-from", help="Reuse a previous isolated QA card by exact run directory name")
    parser.add_argument("--shot-every", type=int, default=360)
    parser.add_argument("--trace-frame", type=int)
    parser.add_argument("--copy-dump", type=int)
    parser.add_argument("--camera-trace", action="store_true")
    parser.add_argument("--diagnostic-shorten-movies", action="store_true",
                        help="developer comparison only: use the donor one-frame movie switch, not baseline/campaign acceptance")
    parser.add_argument("--show-inactive", action="store_true", help="Show the game without taking focus; default hidden")
    args = parser.parse_args()
    limit = 510 if args.extended_scenario else 150
    shot_min = 900 if args.extended_scenario else 180
    max_input = 31000 if args.extended_scenario else 12000
    script_times = [int(x) for e in args.script.split(",") if e for x in e.split(":")[0].split("-")]
    if (os.name != "nt" or not re.fullmatch(r"[a-z0-9][a-z0-9_-]{0,40}", args.label)
            or not 8 <= args.seconds <= limit or not (args.shot_every == 0 or args.shot_every >= shot_min)
            or any(t > max_input for t in script_times)):
        parser.error(f"Use Windows, a simple run label, 8–{limit} seconds, screenshot interval 0 or >={shot_min} frames, and bounded input")
    if args.extended_scenario and (args.diagnostic_shorten_movies or args.level is not None):
        parser.error("--extended-scenario is for natural campaign playback, not either diagnostic override")
    try:
        with work_lock():
            run(args)
    except (ValueError, KeyError, OSError) as error:
        parser.exit(2, f"Host QA failed: {error}\n")


def card_files(save: Path) -> list[dict]:
    return [dict(name=p.name, bytes=p.stat().st_size, sha256=file_sha256(inside(p, save))) for p in sorted(save.glob("*.gci"))]


def run(args) -> None:
    from host_win64 import BUILD, EXE, MANIFEST, check_artifact
    preflight()
    lock = read_lock()
    sources = verify_sources(lock)
    manifest = json.loads(inside(MANIFEST).read_bytes())
    check_artifact(manifest)
    if manifest["sourceLockSha256"] != file_sha256(LOCK):
        raise ValueError("Host executable was not built with the current source lock")
    verified, _ = identify(disc_from(args.disc), lock["disc"])
    if manifest["input"]["sha256"] != verified["sha256"]:
        raise ValueError("Host build and disc identity mismatch")
    profile = inside(BUILD / "metalarms.ini", BUILD)
    if profile.is_file():
        cfg = profile.read_text(encoding="mbcs", errors="replace")
        for key in ("pular_videos", "tela_cheia", "widescreen"):
            value = re.findall(r"(?mi)^\s*" + key + r"\s*=\s*(.*?)\s*$", cfg)
            if any(v.strip('"') not in ("", "0") for v in value):
                raise ValueError(f"QA requires default {key}=0 in the untracked host configuration")

    tag = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    path = inside(RUNS / f"{tag}-{args.label}", RUNS)
    shots = inside(path / "shots", path)
    shots.mkdir(parents=True, exist_ok=False)
    if args.profile_from:
        if not re.fullmatch(r"\d{8}T\d{12}Z-[a-z0-9_-]{1,41}", args.profile_from):
            raise ValueError("Provide the exact run directory identifier of a prior QA card")
        save = inside(RUNS / args.profile_from / "card", RUNS)
        if not save.is_dir():
            raise ValueError("Prior QA card not found")
    else:
        save = inside(path / "card", path)
        save.mkdir()
    before = card_files(save)
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("MA_")}
    env.update(MA_DSP_ROM=str(sources["dolphin/dsp/dsp_rom.bin"].parent), MA_SAVE_DIR=str(save),
               MA_MOUSE="0", MA_SCALE="1", MA_VSYNC="1", MA_ANISO="0",
               MA_SHOT_DIR=str(shots), MA_SHOT_EVERY=str(args.shot_every), MA_INPUT=args.script)
    if args.level is not None:
        env["MA_LEVEL"] = str(args.level)
    if args.trace_frame is not None:
        env["MA_GX_TRACE"] = str(args.trace_frame)
    if args.copy_dump is not None:
        env["MA_COPY_DUMP"] = str(args.copy_dump)
    if args.camera_trace:
        env["MA_TRACE"] = SCENE_TRACE
    if args.diagnostic_shorten_movies:
        env["MA_SKIP_MOVIES"] = "1"
    log = inside(path / "game.log", path)
    options = dict(script=args.script, level=args.level, duration=args.seconds, shotEvery=args.shot_every,
                   traceFrame=args.trace_frame, copyDump=args.copy_dump, cameraTrace=args.camera_trace,
                   extendedScenario=args.extended_scenario,
                   moviesSkipped=args.diagnostic_shorten_movies,
                   moviePolicy="diagnostic one-frame cap" if args.diagnostic_shorten_movies else "original",
                   window="shown-inactive" if args.show_inactive else "hidden-requested",
                   scale=1, vsync=1, anisotropy=0)
    receipt = inside(path / "summary.json", path)
    summary = dict(schemaVersion=1, run=path.name, discSha256=verified["sha256"], artifacts=manifest["artifacts"],
                   options=options, qaCard=str(save.relative_to(ROOT)), cardBefore=before)
    atomic_json(receipt, summary | {"result": "started"})
    si = subprocess.STARTUPINFO()
    si.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    si.wShowWindow = 4 if args.show_inactive else 0
    start = time.monotonic()
    stop = "natural exit"
    close_posted = False
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    prior_mode = kernel.SetErrorMode(0x0001 | 0x0002)
    try:
        with log.open("wb") as stream:
            proc = subprocess.Popen([str(EXE), "-v", verified["verifiedFile"]["path"]], cwd=path, env=env,
                                    stdout=stream, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                                    startupinfo=si, creationflags=subprocess.CREATE_NO_WINDOW)
            print(f"Started isolated QA {path.name} (PID {proc.pid})", flush=True)
            try:
                gate_checked = False
                while proc.poll() is None and time.monotonic() - start < args.seconds and log.stat().st_size < 32 * 1024**2:
                    if args.extended_scenario and not gate_checked and time.monotonic() - start >= 100:
                        gate_checked = True
                        reached = log.read_bytes()
                        if b"[fase] carregando " not in reached or b"gc_intro$.bik" not in reached:
                            stop = "extended gate: expected mission and original intro never reached"
                            break
                    time.sleep(0.35)
            finally:
                if proc.poll() is None:
                    if stop == "natural exit":
                        stop = "diagnostic window elapsed" if time.monotonic() - start >= args.seconds else "log size limit"
                    close_posted = closer(proc.pid)
                    if close_posted:
                        try:
                            proc.wait(timeout=5)
                        except subprocess.TimeoutExpired:
                            pass
                    if proc.poll() is None:
                        proc.terminate()
                        proc.wait(timeout=5)
                        stop += " (owned process terminated)"
    finally:
        kernel.SetErrorMode(prior_mode)
    observations = collect(log)
    status = "observations, not an automatic pass"
    if (observations["faults"] or not observations["booted"] or stop.startswith("extended gate:")
            or (proc.returncode and not stop.endswith("terminated)"))):
        status = "failed or incomplete"
    summary.update(result=status, stop=stop, exit=proc.returncode, closePosted=close_posted,
                   seconds=round(time.monotonic()-start, 3),
                   cardAfter=card_files(save), screenshots=file_images(shots), observations=observations)
    atomic_json(receipt, summary)
    print(f"{receipt.relative_to(ROOT)}: {status}; {len(summary['screenshots'])} screenshots; "
          f"{len(observations['rt'])} heartbeats; stages {observations['levels']}; exit {proc.returncode}", flush=True)


if __name__ == "__main__":
    main()
