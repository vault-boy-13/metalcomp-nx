"""Read-only Loader.rel range probe for existing Windows host QA logs."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

from gc_input.identify import ROOT, file_sha256, identify, inside, read_exact
from host_baseline import disc_from
from host_sources import read_lock

DVD = re.compile(rb"DVD: leu\s+([0-9A-F]+) bytes do disco ([0-9A-F]+) para [0-9A-F]+")
RUNS = ROOT / "runs/host"


def loader_span(fst: bytes, capacity: int) -> tuple[int, int]:
    if len(fst) < 12 or fst[0] != 1:
        raise ValueError("Missing FST root")
    count = struct.unpack_from(">I", fst, 8)[0]
    if not 1 <= count <= len(fst) // 12:
        raise ValueError("Bad FST count")
    hits = []
    for i in range(1, count):
        word, start, size = struct.unpack_from(">III", fst, i * 12)
        name = 12 * count + (word & 0xFFFFFF)
        end = fst.find(b"\0", name)
        if end < 0 or word >> 24 not in (0, 1):
            raise ValueError("Bad FST entry")
        if word >> 24 == 0 and fst[name:end] == b"Loader.rel":
            if size == 0 or start + size > capacity:
                raise ValueError("Bad Loader.rel span")
            hits.append((start, start + size))
    if len(hits) != 1:
        raise ValueError("Expected one Loader.rel")
    return hits[0]


def scan(lines, span: tuple[int, int], capacity: int) -> dict:
    begin, end = span
    rows = overlaps = failures = malformed = 0
    digest = hashlib.sha256()
    for line in lines:
        digest.update(line)
        if b"DVD: falha" in line:
            failures += 1
        if b"DVD: leu" not in line:
            continue
        match = DVD.fullmatch(line.strip())
        if not match:
            malformed += 1
            continue
        length, start = (int(field, 16) for field in match.groups())
        if start + length > capacity:
            malformed += 1
            continue
        rows += 1
        if max(start, begin) < min(start + length, end):
            overlaps += 1
    return dict(rows=rows, overlaps=overlaps, failures=failures, malformed=malformed,
                logSha256=digest.hexdigest())


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disc", type=Path)
    args = parser.parse_args()
    disc = disc_from(args.disc)
    info, _ = identify(disc, read_lock()["disc"])
    with disc.open("rb") as stream:
        fst = read_exact(stream, info["fst"]["offset"], info["fst"]["bytes"], info["bytes"], "FST")
    span = loader_span(fst, info["bytes"])
    exe = file_sha256(ROOT / "build/host/metalarms.exe")
    runs, excluded = {}, []
    for log in sorted(inside(RUNS).glob("*/game.log")):
        path = inside(log, RUNS)
        receipt = inside(path.with_name("summary.json"), RUNS)
        if not receipt.is_file():
            excluded.append(log.parent.name)
            continue
        summary = json.loads(receipt.read_bytes())
        if (summary.get("discSha256") != info["sha256"]
                or summary.get("artifacts", {}).get("metalarms.exe") != exe):
            excluded.append(log.parent.name)
            continue
        with path.open("rb") as stream:
            runs[log.parent.name] = scan(stream, span, info["bytes"])
    totals = {k: sum(row[k] for row in runs.values()) for k in ("rows", "overlaps", "failures", "malformed")}
    print(json.dumps(dict(disc=info["sha256"], exe=exe, span=span, totals=totals,
                          runs=runs, excluded=excluded), indent=2))
    if not runs or totals["malformed"] or any(not row["rows"] for row in runs.values()):
        parser.exit(2, "Incomplete DVD log sample\n")


if __name__ == "__main__":
    main()
