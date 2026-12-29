"""Generate and validate the native host source manifest, never via donor scripts."""
from __future__ import annotations

import json
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

from gc_input.identify import ROOT, LOCK, DOL_PATH, atomic_json, file_sha256, inside

OUT = ROOT / "generated/host/GM5E7D-v1"
MANDATORY = {"ppc_table.c", "ppc_funcs.h", "ppc_syms.h"}
PART = re.compile(r"ppc_funcs_(\d{3})\.c\Z")
ENTRIES = re.compile(rb"\{0x([0-9A-F]{8})u, f_([0-9A-F]{8})\}")
GEN_INPUTS = ("d/recomp/gen.py", "d/config/GM5E7D/symbols.txt", "d/config/GM5E7D/hle.txt")


def inventory(path: Path, entry: int) -> tuple[dict[str, str], int]:
    names, chunks, result = set(), [], {}
    for p in sorted(path.iterdir(), key=lambda p: p.name):
        if p.name == "manifest.json":
            continue
        chunk = PART.fullmatch(p.name)
        if not (p.is_file() and p.stat().st_size and (p.name in MANDATORY or chunk)):
            raise ValueError(f"Unexpected generated output: {p.name}")
        if chunk:
            chunks.append(int(chunk[1]))
        names.add(p.name)
        result[p.name] = file_sha256(inside(p, path))
    if not MANDATORY <= names or not chunks or sorted(chunks) != list(range(len(chunks))):
        raise ValueError("Incomplete generated source set")
    table = (path / "ppc_table.c").read_bytes()
    matches = ENTRIES.findall(table)
    addresses = [int(a, 16) for a, _ in matches]
    count = re.search(rb"const u32 g_ppc_func_count = (\d+);", table)
    if (not count or int(count[1]) != len(addresses) or entry not in addresses
            or addresses != sorted(set(addresses)) or not all(a == b for a, b in matches)
            or len(chunks) != (len(addresses) + 399) // 400):
        raise ValueError("Dispatch table cardinality, entry address or chunk count does not match")
    return result, len(addresses)


def generate(verified: dict, sources: dict[str, Path], report: Path) -> dict:
    out = inside(OUT)
    spec = dict(schemaVersion=1, disc=verified["sha256"], dol=verified["dol"]["sha256"],
                inputs={p: file_sha256(sources[p]) for p in GEN_INPUTS},
                python=sys.version.split()[0], chunk=400)
    if out.exists():
        manifest = json.loads((out / "manifest.json").read_bytes())
        got, count = inventory(out, verified["dol"]["entry"])
        if manifest["spec"] != spec or manifest["files"] != got or manifest["functionCount"] != count:
            raise ValueError("Stale or changed generated content. Not reusing or overwriting its slot.")
        print(f"Reuse verified generated manifest ({count:,} native entries)", flush=True)
        return manifest
    out.parent.mkdir(parents=True, exist_ok=True)
    by, symbols, hle = (sources[p] for p in GEN_INPUTS)
    with TemporaryDirectory(prefix="host-gen-", dir=out.parent) as temp:
        temp = inside(Path(temp), out.parent)
        tree = temp / "files"
        args = [sys.executable, "-I", "-B", "-X", "utf8", str(by), str(DOL_PATH),
                str(symbols), str(tree), "--hle", str(hle), "--chunk", "400"]
        with report.open("wb") as stream:
            run = subprocess.run(args, cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT, timeout=300)
        lines = report.read_text(encoding="utf-8", errors="replace")
        print(lines, flush=True)
        if run.returncode:
            raise ValueError(f"Generator failed with exit {run.returncode}; see {report.relative_to(ROOT)}")
        got, count = inventory(tree, verified["dol"]["entry"])
        manifest = {"spec": spec, "files": got, "functionCount": count, "generatorOutput": lines.splitlines()}
        atomic_json(tree / "manifest.json", manifest)
        if out.exists():
            raise ValueError("Generated slot appeared concurrently; not replacing it")
        inside(tree, out.parent).rename(inside(out, out.parent))
    return manifest
