"""Metalcomp NX: reproducible pinned Windows x86-64 reference build from an owned GameCube disc."""
from __future__ import annotations

import argparse
from contextlib import contextmanager
import json
import os
from pathlib import Path
import sys
import time

from gc_input.identify import ROOT, atomic_json, identify, ensure_dol, inside
from host_codegen import generate
from host_sources import preflight, read_lock, verify_sources

REPORTS = ROOT / "reports/host"


def disc_from(arg: Path | None) -> Path:
    if arg is not None:
        path = arg
    else:
        config = ROOT / "config/workspace.local.json"
        if not config.is_file():
            raise ValueError("Pass --disc <owned raw ISO/GCM> or set game.input in config/workspace.local.json")
        entry = json.loads(config.read_bytes())["game"]
        if entry["platform"] != "gamecube" or not entry["input"]:
            raise ValueError("Local configuration must select gamecube and a raw ISO/GCM")
        path = Path(entry["input"])
    return ROOT / path if not path.is_absolute() else path


@contextmanager
def work_lock():
    # Keep one writer for this project's generated/host, build/host and reports/host.
    directory = inside(REPORTS)
    directory.mkdir(parents=True, exist_ok=True)
    with inside(directory / ".lock", directory).open("a+b") as lockfile:
        if os.name == "nt":
            import msvcrt
            lockfile.seek(0)
            try:
                msvcrt.locking(lockfile.fileno(), msvcrt.LK_NBLCK, 1)
            except OSError as error:
                raise ValueError("Another host build/generate/QA run owns the project slot") from error
        else:
            import fcntl
            try:
                fcntl.flock(lockfile.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
            except OSError as error:
                raise ValueError("Another host build/generate/QA run owns the project slot") from error
        yield


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("verify", "fetch", "generate", "build"))
    parser.add_argument("--disc", type=Path)
    parser.add_argument("--jobs", type=int, default=2, choices=range(1, 5))
    args = parser.parse_args()
    if args.disc is not None and args.action not in ("generate", "build"):
        parser.error("--disc needs generate or build")
    try:
        lock = read_lock()
        minimum = tuple(map(int, lock["minimumPython"].split(".")))
        if sys.version_info[:2] < minimum:
            raise ValueError(f"Native Python {lock['minimumPython']}+ is required")
        if args.action == "verify":
            count = len(verify_sources(lock))
            print(f"Verified {count} pinned files; no network, game input or outputs")
            return
        if args.action == "build" and os.name != "nt":
            raise ValueError("The chosen reference build is Windows x86-64 with D3D11")
        with work_lock():
            available = preflight()
            sources = verify_sources(lock, fetch=args.action == "fetch")
            print(f"Verified {len(sources)} pinned files; {available / 1024**3:.2f} GiB free", flush=True)
            if args.action == "fetch":
                return
            verified, data = identify(disc_from(args.disc), lock["disc"])
            ensure_dol(data, verified["dol"]["sha256"])
            atomic_json(REPORTS / "input.json", verified)
            print(f"Verified {verified['gameId']} rev{verified['revision']} disc and existing or prepared DOL", flush=True)
            manifest = generate(verified, sources, inside(REPORTS / "codegen.log"))
            if args.action == "build":
                from host_win64 import build
                build(lock, sources, verified, manifest, args.jobs)
    except (OSError, ValueError, KeyError) as error:
        parser.exit(2, f"Host {args.action} failed: {error}\n")


if __name__ == "__main__":
    main()
