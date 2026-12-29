"""Read-only input identity gate for Metalcomp NX's raw GM5E7D host baseline."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import tempfile
from typing import BinaryIO

ROOT = Path(__file__).resolve().parents[2]
LOCK = ROOT / "tools/host-dependencies.lock.json"
DOL_PATH = ROOT / "generated/input/GM5E7D/sys/main.dol"
MEM1_LO, MEM1_HI = 0x80000000, 0x81800000


class InputError(ValueError):
    """The input is malformed, unsupported or differs from the accepted disc."""


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def file_sha256(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def inside(path: Path, parent: Path = ROOT) -> Path:
    path, parent = path.resolve(), parent.resolve()
    if not path.is_relative_to(parent) or path == parent:
        raise InputError(f"Refusing output outside its intended directory: {path}")
    return path


def atomic_bytes(path: Path, data: bytes) -> None:
    path = inside(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    fd, name = tempfile.mkstemp(prefix=path.name + ".", suffix=".tmp", dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as stream:
            stream.write(data)
        os.replace(name, path)
    finally:
        Path(name).unlink(missing_ok=True)


def atomic_json(path: Path, value: object) -> None:
    atomic_bytes(path, (json.dumps(value, indent=2, ensure_ascii=False) + "\n").encode("utf-8"))


def read_exact(stream: BinaryIO, offset: int, length: int, limit: int, label: str) -> bytes:
    if offset < 0 or length < 0 or offset > limit or length > limit - offset:
        raise InputError(f"{label} range outside the input")
    stream.seek(offset)
    data = stream.read(length)
    if len(data) != length:
        raise InputError(f"Short read of {label}")
    return data


def nonoverlap(ranges: list[tuple[int, int]], label: str) -> None:
    previous_end = 0
    for start, end in sorted(ranges):
        if start < previous_end:
            raise InputError(f"Overlapping DOL {label} sections")
        previous_end = end


def dol_layout(header: bytes, capacity: int) -> dict:
    if len(header) != 0x100 or capacity < len(header):
        raise InputError("Truncated DOL header")
    words = struct.unpack(">64I", header)
    sections = []
    for i, (offset, address, size) in enumerate(zip(words[:18], words[18:36], words[36:54])):
        if not size:
            continue
        if not (0x100 <= offset <= capacity and size <= capacity - offset):
            raise InputError(f"DOL section {i} file range outside the disc")
        if not (MEM1_LO <= address < MEM1_HI and size <= MEM1_HI - address):
            raise InputError(f"DOL section {i} outside MEM1")
        text = i < 7
        if text and (offset | address | size) & 3:
            raise InputError(f"DOL text section {i} is not word-aligned")
        sections.append(dict(index=i, kind="text" if text else "data", offset=offset, address=address, bytes=size))
    if not sections:
        raise InputError("DOL contains no loadable sections")
    nonoverlap([(s["offset"], s["offset"] + s["bytes"]) for s in sections], "file")
    nonoverlap([(s["address"], s["address"] + s["bytes"]) for s in sections], "MEM1")
    bss, bss_size, entry = words[54:57]
    if bss_size and not (MEM1_LO <= bss < MEM1_HI and bss_size <= MEM1_HI - bss):
        raise InputError("DOL BSS outside MEM1")
    texts = [(s["address"], s["address"] + s["bytes"]) for s in sections if s["kind"] == "text"]
    if entry & 3 or not any(a <= entry < b for a, b in texts):
        raise InputError("DOL entry is not in executable text")
    if bss_size and any(a < bss + bss_size and bss < b for a, b in texts):
        raise InputError("DOL BSS overlaps text")
    # The retail linker describes a BSS span that includes late initialized data.
    # BSS/text overlap is invalid; BSS/data overlap is not a DOL parser error.
    return dict(entry=entry, bss=dict(address=bss, bytes=bss_size), sections=sections,
                bytes=max(s["offset"] + s["bytes"] for s in sections))


def inspect(stream: BinaryIO, size: int, pin: dict) -> tuple[dict, bytes]:
    header = read_exact(stream, 0, 0x440, size, "GameCube disc header")
    if header.startswith(b"CISO") or header[0x1C:0x20] != b"\xc2\x33\x9f\x3d":
        raise InputError("Expected uncompressed GameCube ISO/GCM with valid disc magic")
    if header[:6] != pin["gameId"].encode("ascii") or tuple(header[6:8]) != (pin["discNumber"], pin["revision"]):
        raise InputError("Unsupported game ID, disc number or revision")
    if size != pin["bytes"]:
        raise InputError("Unsupported disc byte count")
    dol_offset, fst_offset, fst_size, fst_max = struct.unpack_from(">4I", header, 0x420)
    if dol_offset < 0x2440 or dol_offset != pin["dolOffset"]:
        raise InputError("Unexpected main.dol offset")
    if not (12 <= fst_size <= fst_max <= MEM1_HI - MEM1_LO - 0x2000
            and 0x2440 <= fst_offset <= size and fst_size <= size - fst_offset):
        raise InputError("Invalid FST size or range")
    dol = dol_layout(read_exact(stream, dol_offset, 0x100, size, "DOL header"), size - dol_offset)
    if dol["entry"] != pin["entry"] or dol["bytes"] != pin["dolBytes"]:
        raise InputError("Unexpected DOL entry or size")
    if dol_offset < fst_offset + fst_size and fst_offset < dol_offset + dol["bytes"]:
        raise InputError("FST overlaps main.dol")
    data = read_exact(stream, dol_offset, dol["bytes"], size, "main.dol")
    sha1, digest = hashlib.sha1(data).hexdigest(), sha256(data)
    if (sha1, digest) != (pin["dolSha1"], pin["dolSha256"]):
        raise InputError("DOL hash mismatch for the accepted GM5E7D revision")
    stream.seek(0)
    disc_digest = hashlib.file_digest(stream, "sha256").hexdigest()
    if disc_digest != pin["sha256"]:
        raise InputError("Full disc hash mismatch; a matching DOL alone is not sufficient")
    return dict(gameId=pin["gameId"], discNumber=header[6], revision=header[7],
                format="raw GameCube ISO/GCM", bytes=size, sha256=disc_digest,
                fst=dict(offset=fst_offset, bytes=fst_size, maxBytes=fst_max),
                dol=dict(offset=dol_offset, sha1=sha1, sha256=digest, **dol)), data


def identify(path: Path, pin: dict) -> tuple[dict, bytes]:
    path = path.resolve(strict=True)
    if not path.is_file() or path.suffix.casefold() not in (".iso", ".gcm"):
        raise InputError("Provide the original local raw ISO/GCM file; compressed images are not supported")
    if os.name == "nt" and (path.drive.startswith("\\\\") or ":" in str(path)[2:]):
        raise InputError("The Windows disc path must be a local file, not a UNC path or alternate stream")
    with path.open("rb") as stream:
        before = os.fstat(stream.fileno())
        result, data = inspect(stream, before.st_size, pin)
        after = os.fstat(stream.fileno())
        if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
            raise InputError("The disc changed during verification")
    current = path.stat()
    if (before.st_dev, before.st_ino, before.st_size, before.st_mtime_ns) != (
            current.st_dev, current.st_ino, current.st_size, current.st_mtime_ns):
        raise InputError("The disc path changed during verification")
    result["verifiedFile"] = {"path": str(path), "size": before.st_size, "mtimeNs": before.st_mtime_ns,
                              "device": before.st_dev, "inode": before.st_ino}
    return result, data


def ensure_dol(data: bytes, digest: str) -> None:
    path = inside(DOL_PATH)
    if path.exists():
        if not path.is_file() or file_sha256(path) != digest:
            raise InputError(f"Existing DOL does not match; not overwriting {path.relative_to(ROOT)}")
    else:
        atomic_bytes(path, data)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--prepare-dol", action="store_true", help="reuse or create the single ignored main.dol")
    args = parser.parse_args()
    try:
        verified, data = identify(args.disc, json.loads(LOCK.read_bytes())["disc"])
        if args.prepare_dol:
            ensure_dol(data, verified["dol"]["sha256"])
    except (OSError, ValueError, KeyError) as error:
        parser.exit(2, f"Input verification failed: {error}\n")
    print(json.dumps(verified, indent=2))


if __name__ == "__main__":
    main()
