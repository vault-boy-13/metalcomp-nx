"""Allowlisted, verified local dependencies for the host reference."""
from __future__ import annotations

import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import sys
from urllib.request import HTTPRedirectHandler, Request, build_opener

from gc_input.identify import ROOT, LOCK, atomic_bytes, inside, sha256

CACHE = ROOT / ".deps/host-v1"
DISK_FLOOR = 20 * 1024**3
UPSTREAM = {
    "matheussvml/Metal-Arms-Recompiled": ("782354560c177fbccc4306b04dd25540c52fe1db", "d"),
    "dolphin-emu/dolphin": ("35ac3a3a4245b32ac52cca60a8d33a63e73018ac", "dolphin"),
}


def preflight() -> int:
    available = shutil.disk_usage(ROOT).free
    if available < DISK_FLOOR:
        raise ValueError(f"Need 20 GiB free on the project volume; have {available / 1024**3:.2f} GiB")
    return available


def read_lock() -> dict:
    lock = json.loads(LOCK.read_bytes())
    if lock["schemaVersion"] != 1:
        raise ValueError("Unsupported host dependency lock schema")
    return lock


def normal_path(value: str) -> PurePosixPath:
    token = PurePosixPath(value)
    if (str(token) != value or not re.fullmatch(r"[a-zA-Z0-9._/-]+", value)
            or token.is_absolute() or ".." in token.parts or "." in token.parts):
        raise ValueError(f"Invalid lock path: {value!r}")
    return token


def validate_entry(row: dict) -> Path:
    inferred = UPSTREAM.get(row["repository"])
    local, upstream = normal_path(row["path"]), normal_path(row["upstreamPath"])
    if (not inferred or inferred != (row["revision"], local.parts[0])
            or not re.fullmatch("[0-9a-f]{40}", row["gitBlob"])
            or not re.fullmatch("[0-9a-f]{64}", row["sha256"])
            or not 1 <= row["bytes"] <= 4 * 1024**2
            or row["url"] != f"https://raw.githubusercontent.com/{row['repository']}/{row['revision']}/{upstream}"):
        raise ValueError(f"Invalid locked source identity: {local}")
    cache = inside(CACHE)
    return inside(cache.joinpath(*local.parts), cache)


def verify_blob(row: dict, data: bytes) -> None:
    git_blob = hashlib.sha1(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()
    if (len(data), sha256(data), git_blob) != (row["bytes"], row["sha256"], row["gitBlob"]):
        raise ValueError(f"Source mismatch: {row['path']} (expected locked size, SHA-256 and Git blob)")


class NoRedirect(HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        raise ValueError("Source URL redirected; refusing an unreviewed download location")


def obtain(row: dict) -> bytes:
    req = Request(row["url"], headers={"User-Agent": "Metalcomp-NX-host-source-fetch"})
    with build_opener(NoRedirect()).open(req, timeout=30) as resp:
        data = resp.read(row["bytes"] + 1)
    verify_blob(row, data)
    return data


def verify_sources(lock: dict, *, fetch: bool = False) -> dict[str, Path]:
    # Validate the entire lock before any network request; no discovery, archive or clone.
    pairs = [(row, validate_entry(row)) for row in lock["files"]]
    result = {row["path"]: path for row, path in pairs}
    if not result or len({str(p).casefold() for p in result.values()}) != len(pairs):
        raise ValueError("Empty lock or conflicting destinations")
    pending = []
    for row, path in pairs:
        if path.is_file():
            with path.open("rb") as stream:
                verify_blob(row, stream.read(row["bytes"] + 1))
        elif path.exists():
            raise ValueError(f"Expected file in host source cache: {row['path']}")
        elif fetch:
            pending.append((row, path))
        else:
            raise ValueError(f"Missing {row['path']}; run the explicit host 'fetch' once")
    # Source integrity is checked before each write; keep any already verified files if a later
    # network operation fails. Never repair/replace unexpected bytes implicitly.
    for row, path in pending:
        print(f"Fetch {row['path']}", flush=True)
        atomic_bytes(path, obtain(row))
    return result
