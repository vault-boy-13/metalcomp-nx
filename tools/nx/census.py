"""Independent static census of the accepted DOL (not a reachability trace or REL decoder)."""
from __future__ import annotations

import argparse
from bisect import bisect_right
from collections import Counter
import json
from pathlib import Path
import re
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from gc_input.identify import DOL_PATH, ROOT, atomic_json, dol_layout, file_sha256
from host_sources import read_lock, validate_entry, verify_blob

SYM = re.compile(r"^\S+\s*=\s*\.[\w]+\s*:\s*0x([0-9a-fA-F]+);\s*//\s*(.*)")
SIZE = re.compile(r"\bsize:0x([0-9a-fA-F]+)\b")
FIXED = {(31, 20): "lwarx", (31, 150): "stwcx.", (31, 598): "sync",
         (31, 854): "eieio", (19, 150): "isync", (19, 50): "rfi",
         (31, 339): "mfspr", (31, 467): "mtspr", (31, 371): "mftb",
         (31, 1014): "dcbz", (4, 1014): "dcbz_l", (31, 982): "icbi",
         (31, 54): "dcbst", (31, 86): "dcbf", (31, 246): "dcbtst", (31, 278): "dcbt",
         (31, 83): "mfmsr", (31, 146): "mtmsr", (31, 310): "eciwx", (31, 438): "ecowx"}


def symbol_ranges(data: str, sect: list[dict]) -> tuple[list[tuple[int, int]], int]:
    valid, outside = [], 0
    for line in data.splitlines():
        if (match := SYM.match(line)) and "type:function" in match[2] and (size := SIZE.search(match[2])):
            start, span = int(match[1], 16), int(size[1], 16)
            if span and not ((start | span) & 3) and any(
                s["address"] <= start < start + span <= s["address"] + s["bytes"] for s in sect
            ):
                valid.append((start, start + span))
            else:
                outside += 1
    merged: list[tuple[int, int]] = []
    for lo, hi in sorted(valid):
        if merged and merged[-1][1] >= lo:
            merged[-1] = (merged[-1][0], max(hi, merged[-1][1]))
        else:
            merged.append((lo, hi))
    return merged, outside


def mark(word: int, state: Counter) -> None:
    primary, xo = word >> 26, (word >> 1) & 0x3ff
    if name := FIXED.get((primary, xo)):
        state[name] += 1
        if name in {"mfspr", "mtspr", "mftb"}:
            spr = ((word >> 16) & 31) | ((word >> 6) & 0x3e0)
            state[f"{name}:SPR{spr}"] += 1
    if (primary == 17):
        state["sc"] += 1
    if primary == 19 and xo in (16, 528):
        state["bclr*" if xo == 16 else "bcctr*"] += 1
    if primary in (16, 18, 19) and (primary != 19 or xo in (16, 528)) and word & 1:
        state["link-bit-branch"] += 1
    if primary == 16 or primary == 19 and xo == 16:
        if not (word >> 23) & 1:
            state["branch-CTR-test"] += 1
        if not (word >> 25) & 1:
            state["branch-CR-test"] += 1
    if primary in (56, 57, 60, 61):
        state[f"PSQ:D-GQR{(word >> 12) & 7}"] += 1
        state[f"PSQ:D-W{(word >> 15) & 1}"] += 1
    if primary == 4 and xo & 63 in (6, 7, 38, 39):
        state[f"PSQ:X-GQR{(word >> 7) & 7}"] += 1
        state[f"PSQ:X-W{(word >> 10) & 1}"] += 1


def census() -> dict:
    try:
        import capstone as cs
    except ImportError as error:
        raise ValueError("Optional native Capstone 5 with CS_MODE_PS is needed for an actual DOL census") from error
    lock = read_lock()
    if not DOL_PATH.is_file() or file_sha256(DOL_PATH) != lock["disc"]["dolSha256"]:
        raise ValueError("The single pinned derived DOL does not match; run the input gate first")
    row = next(f for f in lock["files"] if f["path"] == "d/config/GM5E7D/symbols.txt")
    metadata = validate_entry(row).read_bytes()
    verify_blob(row, metadata)
    data = DOL_PATH.read_bytes()
    sections = [s for s in dol_layout(data[:256], len(data))["sections"] if s["kind"] == "text"]
    ranges, excluded = symbol_ranges(metadata.decode("utf-8"), sections)
    begins = [a for a, _ in ranges]
    decoder = cs.Cs(cs.CS_ARCH_PPC, cs.CS_MODE_32 | cs.CS_MODE_BIG_ENDIAN | cs.CS_MODE_PS)
    decoder.skipdata = True
    hist = {kind: Counter() for kind in ("symbol_text", "other_text")}
    raw = {kind: Counter() for kind in hist}
    words = Counter()
    for sec in sections:
        off, addr, size = (sec[k] for k in ("offset", "address", "bytes"))
        last = addr
        for ip, width, mn, _ in decoder.disasm_lite(data[off:off + size], addr):
            if width != 4 or ip != last:
                raise ValueError("unexpected Capstone gap or width in the fixed-width PPC pass")
            last += width
            at = bisect_right(begins, ip) - 1
            where = "symbol_text" if at >= 0 and ip < ranges[at][1] else "other_text"
            words[where] += 1
            hist[where][mn or ".byte"] += 1
            mark(struct.unpack_from(">I", data, off + ip - addr)[0], raw[where])
        if last != addr + size:
            raise ValueError("Capstone did not reach the end of the executable section")
    if sum(words.values()) != sum(s["bytes"] // 4 for s in sections):
        raise ValueError("census cardinality mismatch")
    # Explicit zeros for the raw instruction/state sentinels. Raw text can include data or aliases.
    for category in raw:
        for name in FIXED.values():
            raw[category].setdefault(name, 0)
    return {"scope": "static DOL executable sections; not dynamic, no REL; other_text may be data",
            "method": "Capstone ppc32 big-endian PS mode and independent fixed bit fields",
            "disassembler": {"name": "Capstone", "version": cs.__version__, "core": list(cs.cs_version())},
            "dolSha256": lock["disc"]["dolSha256"], "symbolsSha256": row["sha256"],
            "executableSections": len(sections), "mergedSymbolRanges": len(ranges),
            "excludedSymbolRanges": excluded, "words": dict(words),
            "mnemonics": {k: dict(sorted(v.items())) for k, v in hist.items()},
            "rawSentinels": {k: dict(sorted(v.items())) for k, v in raw.items()}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--save", action="store_true", help="save aggregate-only ignored reports/nx-m0/census.json")
    args = parser.parse_args()
    stats = census()
    if args.save:
        atomic_json(ROOT / "reports/nx-m0/census.json", stats)
    print(json.dumps({k: v for k, v in stats.items() if k != "mnemonics"}, indent=2))


if __name__ == "__main__":
    main()
