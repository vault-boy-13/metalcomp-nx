"""Build the AOT GameCube code with the unmodified pinned donor's Windows runtime."""
from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor, as_completed
from datetime import datetime, timezone
import json
from pathlib import Path
import struct
import subprocess
import time

from gc_input.identify import ROOT, LOCK, atomic_json, file_sha256, inside, sha256
from host_codegen import OUT
from host_msvc import SUBPROCESS_FLAGS, detect

BUILD = ROOT / "build/host"
EXE = BUILD / "metalarms.exe"
MANIFEST = BUILD / "manifest.json"
LINK_FLAGS = ["/nologo", "/DEBUG:FULL", "/INCREMENTAL:NO", "/Brepro", "/STACK:16777216",
              "/SUBSYSTEM:WINDOWS", "/ENTRY:mainCRTStartup", "/PDBALTPATH:%_PDB%"]


def stable_digest(value: object) -> str:
    return sha256(json.dumps(value, sort_keys=True, ensure_ascii=False).encode("utf-8"))


def git(*args: str) -> bytes:
    return subprocess.check_output(["git", "-C", str(ROOT), *args], timeout=30, creationflags=SUBPROCESS_FLAGS)


def workspace_identity() -> dict:
    commit = git("rev-parse", "HEAD").decode("ascii").strip()
    changes = git("status", "--porcelain=v2", "--untracked-files=all").decode("utf-8", errors="replace")
    extra = {}
    for value in git("ls-files", "-z", "--others", "--exclude-standard").decode("utf-8").split("\0"):
        if value:
            extra[value] = file_sha256(inside(ROOT / value))
    return dict(commit=commit, status=changes.splitlines(), trackedDiffSha256=sha256(git("diff", "--binary", "HEAD", "--")),
                untrackedFiles=extra)


def run_tool(args: list[str], env: dict, log: Path, timeout: int) -> None:
    log = inside(log)
    with log.open("wb") as stream:
        stream.write((subprocess.list2cmdline(args) + "\n").encode("utf-8"))
        stream.flush()
        try:
            run = subprocess.run(args, cwd=BUILD, env=env, stdout=stream, stderr=subprocess.STDOUT,
                                 timeout=timeout, creationflags=SUBPROCESS_FLAGS)
        except subprocess.TimeoutExpired as error:
            raise ValueError(f"{Path(args[0]).name} timed out after {timeout}s: {log.relative_to(ROOT)}") from error
    if run.returncode:
        last = log.read_bytes()[-5000:].decode("mbcs", errors="replace")
        raise ValueError(f"{Path(args[0]).name} exited {run.returncode}: {log.relative_to(ROOT)}\n{last}")


def pe_machine(path: Path) -> int:
    with path.open("rb") as file:
        dos = file.read(64)
        if len(dos) != 64 or dos[:2] != b"MZ":
            raise ValueError("Artifact has no PE DOS header")
        file.seek(struct.unpack_from("<I", dos, 0x3C)[0])
        coff = file.read(26)
    if len(coff) != 26 or coff[:4] != b"PE\0\0" or coff[24:26] != b"\x0b\x02":
        raise ValueError("Artifact is not a PE32+ image")
    return struct.unpack_from("<H", coff, 4)[0]


def check_artifact(manifest: dict) -> None:
    if manifest["target"] != "win-x64-d3d11" or pe_machine(inside(EXE)) != 0x8664:
        raise ValueError("The host executable is not the expected x64 PE")
    if set(manifest["artifacts"]) != {"metalarms.exe", "metalarms.pdb", "metalarms.map"}:
        raise ValueError("The artifact receipt is incomplete")
    for artifact, expected in manifest["artifacts"].items():
        if file_sha256(inside(BUILD / artifact, BUILD)) != expected:
            raise ValueError(f"Artifact drift: {artifact}")


def build(lock: dict, sources: dict[str, Path], verified: dict, generated: dict, jobs: int) -> None:
    started = time.monotonic()
    win = lock["windows"]
    build_dir = inside(BUILD)
    receipt = inside(MANIFEST, build_dir)
    cl, link, env, compiler = detect(win)
    print(f"Toolchain {compiler['banners']['cl']} / SDK {compiler['windowsSdk']}", flush=True)

    object_dir = inside(build_dir / "obj", build_dir)
    log_dir = inside(build_dir / "logs", build_dir)
    for folder in (object_dir, log_dir):
        folder.mkdir(parents=True, exist_ok=True)
    runtime = inside(sources["d/runtime/ppc.h"].parent)
    guest = inside(OUT)
    runtime_flags = win["runtimeFlags"]
    guest_flags = [*win["guestFlags"], "/utf-8"]
    base_flags = ["/nologo", "/c", "/MT", f"/I{runtime}", f"/I{guest}"]
    outputs = ["/OUT:metalarms.exe", "/PDB:metalarms.pdb", "/MAP:metalarms.map"]
    files = {path: inside(guest / path, guest) for path in generated["files"] if path.endswith(".c")}
    runtime_src = {path: p for path, p in sources.items() if path.startswith("d/runtime/") and path.endswith((".c", ".cpp"))}
    if not runtime_src or any("test_stubs" in p for p in runtime_src):
        raise ValueError("Host runtime set is empty or contains a test stub")
    files.update(runtime_src)
    deps = dict(runtimeHeaders={path: file_sha256(p) for path, p in sources.items()
                                if path.startswith("d/runtime/") and path.endswith(".h")},
                generatedHeaders={p: h for p, h in generated["files"].items() if p.endswith(".h")})
    build_config = dict(toolchain=compiler, flags=dict(base=base_flags, guest=guest_flags, runtime=runtime_flags,
                        link=LINK_FLAGS + outputs + win["libraryNames"]), headers=deps,
                        tools={p: file_sha256(ROOT / "tools" / p) for p in (
                            "host_win64.py", "host_msvc.py", "host_codegen.py", "host_sources.py", "host_baseline.py", "gc_input/identify.py")})
    objs = {}
    all_hashes = {item["path"]: item["sha256"] for item in lock["files"]} | generated["files"]
    compile_config_key = stable_digest({k: build_config[k] for k in ("toolchain", "flags", "headers")})
    def compile_one(item_path: str) -> tuple[str, str, bool]:
        src = files[item_path]
        name = item_path.removeprefix("d/runtime/").replace("/", "_")
        obj = inside(object_dir / (name + ".obj"), object_dir)
        stamp = inside(object_dir / (name + ".json"), object_dir)
        config = stable_digest([compile_config_key, item_path, all_hashes[item_path]])
        if obj.is_file() and stamp.is_file():
            previous = json.loads(stamp.read_bytes())
            if previous["config"] == config and previous["sha256"] == file_sha256(obj):
                return item_path, previous["sha256"], False
        stamp.unlink(missing_ok=True)
        args = [str(cl), *base_flags, *(runtime_flags if item_path in runtime_src else guest_flags),
                f"/Fo{obj}", str(src)]
        run_tool(args, env, log_dir / (name + ".log"), 900)
        digest = file_sha256(obj)
        atomic_json(stamp, dict(config=config, sha256=digest))
        return item_path, digest, True

    print(f"Compile/check {len(files)} translation units with at most {jobs} below-normal workers", flush=True)
    built = 0
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        futures = {pool.submit(compile_one, item): item for item in sorted(files)}
        for f in as_completed(futures):
            try:
                item_path, digest, fresh = f.result()
                obj_name = item_path.removeprefix("d/runtime/").replace("/", "_") + ".obj"
                objs[item_path] = dict(file=obj_name, sha256=digest)
                if fresh:
                    built += 1
                    print(f"Built {item_path} ({len(objs)}/{len(files)})", flush=True)
            except Exception:
                for pending in futures:
                    pending.cancel()
                raise
    config_id = stable_digest(dict(config=build_config, objects=objs, lock=file_sha256(LOCK), dol=verified["dol"]["sha256"]))
    old = json.loads(receipt.read_bytes()) if receipt.is_file() else None
    if old and old.get("buildConfigSha256") == config_id:
        check_artifact(old)
        print(f"Reuse verified x64 EXE, PDB and map: {old['artifacts']['metalarms.exe']}", flush=True)
        return
    receipt.unlink(missing_ok=True)
    args = [str(link), *LINK_FLAGS, *outputs,
            *(str(object_dir / objs[p]["file"]) for p in sorted(objs)), *win["libraryNames"]]
    run_tool(args, env, log_dir / "link.log", 300)
    # Verify a real x64 executable and its identity before writing a successful build receipt.
    artifacts = {name: file_sha256(inside(build_dir / name, build_dir))
                 for name in ("metalarms.exe", "metalarms.pdb", "metalarms.map")}
    manifest = dict(schemaVersion=1, target="win-x64-d3d11", generatedFunctionCount=generated["functionCount"],
                    source=workspace_identity(), sourceLockSha256=file_sha256(LOCK), generatorSpec=generated["spec"],
                    generatedManifestSha256=file_sha256(inside(OUT / "manifest.json", OUT)), objects=objs,
                    input={k: verified[k] for k in ("gameId", "revision", "sha256", "dol")},
                    buildConfigSha256=config_id, config=build_config, artifacts=artifacts, jobs=jobs, compiled=built,
                    endedUtc=datetime.now(timezone.utc).isoformat(), seconds=round(time.monotonic() - started, 3))
    check_artifact(manifest)
    atomic_json(receipt, manifest)
    print(f"Built Windows x86-64 PE: {EXE.relative_to(ROOT)}, SHA-256 {artifacts['metalarms.exe']}", flush=True)
