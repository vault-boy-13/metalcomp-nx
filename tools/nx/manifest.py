"""Verify an offline Metalcomp NX v1 receipt; never run commands supplied by the receipt."""
from __future__ import annotations

import argparse
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from gc_input.identify import DOL_PATH, ROOT, InputError, file_sha256, identify, sha256
from host_baseline import disc_from
from host_codegen import GEN_INPUTS, inventory
from host_sources import read_lock

from nx.artifact import (ARCHIVES, Rejection, dksh, elf_header, linked_elf, linked_nro,
                         need, verify_map)

TARGET = "aarch64-none-elf"
POLICY = ["-mcpu=cortex-a57", "-mtp=soft", "-fPIE", "-O2",
          "-fno-fast-math", "-ffp-contract=off", "-fno-strict-aliasing", "-fwrapv"]
GEN_ARGS = ["-I", "-B", "-X", "utf8", "$emitter", "$dol", "$symbols", "$generated",
            "--hle", "$hle", "--chunk", "400"]
DISALLOWED = {"references", ".git", "original", "runs", "captures", "keys", "firmware", "sdk", "saves"}
OBJECT_LIMIT = 256 * 1024**2
ROLES = {"tool", "package", "header", "spec", "archive", "startup", "codegen",
         "source", "lock", "abi", "object", "proof", "shader", "elf", "map", "nro"}


def packed(value: object) -> bytes:
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True,
                      allow_nan=False).encode("ascii")


def digest(value: object) -> str:
    return sha256(packed(value))


def read_json(path: Path) -> dict:
    def unique(pairs):
        result = {}
        for key, value in pairs:
            need(key not in result, "DUPLICATE_JSON_KEY", "manifest", f"duplicate {key}")
            result[key] = value
        return result

    need(path.stat().st_size <= 16 * 1024**2, "SCHEMA", "manifest", "manifest is too large")
    return json.loads(path.read_bytes(), object_pairs_hook=unique)


def digest_ok(s: str, size: int = 64) -> bool:
    return isinstance(s, str) and re.fullmatch(f"[0-9a-f]{{{size}}}", s) is not None


def fields(obj: dict, expected: str, where: str) -> None:
    need(isinstance(obj, dict) and set(obj) == set(expected.split()), "SCHEMA", where,
         f"required keys: {expected}")


def logical(path: str) -> tuple[str, str]:
    root, sep, rel = path.partition(":")
    p = PurePosixPath(rel)
    need(bool(sep and re.fullmatch(r"[a-z0-9_-]+", root) and rel
              and re.fullmatch(r"[A-Za-z0-9_./+-]+", rel) and str(p) == rel and not p.is_absolute()
              and all(x not in ("..", ".") and not x.endswith(".") for x in p.parts)),
         "PATH_OUTSIDE_ROOT", path, "expected canonical root:relative/path, no traversal or absolute/ADS path")
    return root, rel


def rooted(roots: dict[str, Path], key: str) -> Path:
    name, rel = logical(key)
    need(name in roots, "UNKNOWN_ROOT", key, "root was not provided by caller")
    parts = PurePosixPath(rel).parts
    root = roots[name].resolve()
    path = (root / rel).resolve()
    need(path.is_relative_to(root) and path != root, "PATH_OUTSIDE_ROOT", key,
         "resolved path escapes its declared root")
    forbidden = DISALLOWED if name == "project" else DISALLOWED - {"sdk"}
    need(not (forbidden & set(p.casefold() for p in (*parts, *path.relative_to(root).parts))),
         "WORKSPACE_SEPARATION", key, "reference checkout/owner data is not a build-graph input")
    if name == "project":
        components = path.relative_to(root).parts
        need(not any(parts[:len(prefix)] == prefix or components[:len(prefix)] == prefix
                     for prefix in (("build",), ("generated",), (".local",))),
             "WORKSPACE_SEPARATION", key, "host/local outputs cannot masquerade as project inputs")
    if name == "work":
        need(path.relative_to(root).parts == parts, "PATH_OUTSIDE_ROOT", key, "output path is redirected")
    return path


def require_file(roots: dict[str, Path], key: str) -> Path:
    path = rooted(roots, key)
    need(path.is_file(), "MISSING_DEPENDENCY", key, "required pinned file is missing")
    return path


def bounded(path: Path, limit: int = OBJECT_LIMIT) -> bytes:
    need(path.stat().st_size <= limit, "ARTIFACT_SIZE", path.name, "file exceeds v1 verification bound")
    return path.read_bytes()


def file_stamp(path: Path, role: str) -> dict:
    return {"role": role, "bytes": path.stat().st_size, "sha256": file_sha256(path)}


def verify_files(receipt: dict, roots: dict) -> dict[str, Path]:
    files = receipt["files"]
    need(isinstance(files, dict) and 0 < len(files) <= 16384, "SCHEMA", "files", "file inventory required")
    result, seen = {}, set()
    for key, row in sorted(files.items()):
        root, _ = logical(key)
        fields(row, "role bytes sha256", key)
        role, size, wanted = row["role"], row["bytes"], row["sha256"]
        need(role in ROLES and type(size) is int and size > 0 and digest_ok(wanted),
             "SCHEMA", key, "invalid file role, size or digest")
        expected_root = ({"elf": "work", "nro": "work", "map": "work", "object": "work",
                          "shader": "work", "proof": "work", "archive": "sdk", "startup": "sdk",
                          "spec": "sdk", "package": "sdk", "codegen": "project",
                          "source": "project", "lock": "project", "abi": "project"}.get(role))
        need(expected_root is None or root == expected_root, "WORKSPACE_SEPARATION", key,
             f"{role} belongs in {expected_root}")
        need(role != "tool" or root in ("sdk", "python"),
             "WORKSPACE_SEPARATION", key, "tools require an explicit SDK/Python root")
        path = require_file(roots, key)
        need(path not in seen, "FILE_ALIAS", key, "file already declared under a different key")
        seen.add(path)
        if role == "archive":
            need(path.name in ARCHIVES and path.suffix == ".a", "UNAPPROVED_ARCHIVE", key,
                 "archive not admitted by the v1 libnx/deko3d link policy")
        if role == "startup":
            need(path.suffix == ".o", "SCHEMA", key, "startup input must be an object")
        need(path.stat().st_size == size and file_sha256(path) == wanted, "HASH_MISMATCH", key,
             f"file does not match pinned size/SHA-256 {wanted}")
        result[key] = path
    return result


def code_pin(pin: dict) -> dict:
    return {k: pin[k] for k in ("gameId", "discNumber", "revision", "bytes", "sha256",
                               "dolOffset", "dolBytes", "dolSha1", "dolSha256", "entry")}


def git_identity(project: Path, files: dict) -> dict:
    active = sorted(k.split(":", 1)[1] for k, v in files.items()
                    if k.startswith("project:") and not k.startswith("project:.deps/")
                    and v["role"] in {"source", "abi", "lock", "header"})
    def git(*args):
        return subprocess.check_output(["git", "-C", str(project), *args], timeout=30)
    tracked = git("diff", "--no-ext-diff", "--no-textconv", "--binary", "HEAD", "--", *active)
    source = {p: files[f"project:{p}"]["sha256"] for p in active}
    return {"commit": git("rev-parse", "HEAD").decode("ascii").strip(),
            "dirtyScope": "active-project-files",
            "dirtySha256": digest({"trackedDiff": sha256(tracked), "activeFileHashes": source})}


def check_generated(receipt: dict, roots: dict[str, Path], pinned: dict) -> None:
    gen = receipt["generated"]
    fields(gen, "tree recipe generatorInputs digest entries files tus", "generated")
    need(gen["tree"] == "work:generated" and gen["recipe"] == GEN_ARGS,
         "CODEGEN_RECIPE", "generated", "unexpected slot or codegen command")
    keys = [f"project:.deps/host-v1/{n}" for n in GEN_INPUTS]
    need(gen["generatorInputs"] == keys, "CODEGEN_RECIPE", "generated", "wrong emitter/symbol/HLE input order")
    for key, name in zip(keys, GEN_INPUTS):
        row = pinned[name]
        locked = {"role": "codegen", "bytes": row["bytes"], "sha256": row["sha256"]}
        need(receipt["files"].get(key) == locked, "CODEGEN_PIN", key, "not the allowlisted Route D file")
    tree = rooted(roots, gen["tree"])
    try:
        # Enforce origin before inventory reads the DOL table; no symlink back to host-generated C.
        need(all(p.resolve().parent == tree and p.resolve().name == p.name
                 and not p.is_symlink() for p in tree.iterdir()), "WORKSPACE_SEPARATION", "generated",
             "generated inventory must belong to this NX slot")
        need(not (tree / "manifest.json").exists(), "STALE_GENERATED", "generated",
             "unexpected foreign generated manifest")
        files, count = inventory(tree, receipt["input"]["entry"])
    except (OSError, InputError) as error:
        raise Rejection("STALE_GENERATED", "generated", "missing or redirected generated inventory") from error
    except ValueError as error:
        if isinstance(error, Rejection):
            raise
        raise Rejection("STALE_GENERATED", "generated", str(error)) from error
    need(gen["files"] == files and gen["entries"] == count and gen["digest"] == digest(files)
         and gen["tus"] == sorted(n for n in files if n.endswith(".c")),
         "STALE_GENERATED", "generated", "generated C/header inventory, order or hash changed")


def check_toolchain(receipt: dict, path: dict) -> None:
    tools = receipt["toolchain"]
    fields(tools, "target versions compiler python pythonRuntime packages", "toolchain")
    versions = tools["versions"]
    fields(versions, "gcc libnx deko3d binutils uam newlib switchTools python", "toolchain.versions")
    files = receipt["files"]
    need(tools["target"] == TARGET and all(isinstance(v, str) and v for v in versions.values()),
         "TOOLCHAIN_INCOMPATIBLE", "toolchain", "missing versions or not the native AArch64 GCC toolchain")
    for key, code, name in (("compiler", "sdk", f"{TARGET}-gcc"),
                            ("python", "python", "python"), ("pythonRuntime", "python", "python")):
        loc = tools[key]
        need(files.get(loc, {}).get("role") == "tool" and loc.startswith(code + ":")
             and path[loc].stem.startswith(name), "TOOLCHAIN_INCOMPATIBLE", key, "missing or wrong pinned tool")
    need(path[tools["python"]] == Path(sys.executable).resolve()
         and versions["python"] == sys.version.split()[0], "TOOLCHAIN_INCOMPATIBLE", "python",
         "run verification with the pinned native Python version")
    fields(tools["packages"], "gcc libnx deko3d binutils uam newlib switchTools", "toolchain.packages")
    package_names = {"gcc": "devkita64-gcc", "libnx": "libnx", "deko3d": "deko3d",
                     "binutils": "devkita64-binutils", "uam": "uam", "newlib": "devkita64-newlib",
                     "switchTools": "switch-tools"}
    for kind, loc in tools["packages"].items():
        need(files.get(loc, {}).get("role") == "package", "TOOLCHAIN_INCOMPATIBLE", kind,
             "missing pinned package record")
        desc = bounded(path[loc], 64 * 1024).decode("utf-8").splitlines()
        for tag, expected in (("%NAME%", package_names[kind]), ("%VERSION%", versions[kind])):
            need(tag in desc and desc.index(tag) + 1 < len(desc) and desc[desc.index(tag) + 1] == expected,
                 "TOOLCHAIN_INCOMPATIBLE", kind, f"installed package {tag} differs from pinned receipt")


def check_abi(receipt: dict, target: str) -> None:
    abi = receipt["abi"]
    fields(abi, "kind version contract", "abi")
    is_package = target == "full_package"
    expected = "nx-contract" if is_package else "compile-only-diagnostic"
    need(abi["kind"] == expected and (abi["version"] == 1 if is_package else abi["version"] is None)
         and receipt["files"].get(abi["contract"], {}).get("role") == "abi",
         "ABI_INCOMPATIBLE", "abi", "partial compile is not a qualified ABI; a package requires ABI v1")
    need(abi["contract"].startswith("project:src/contracts/" if is_package else "project:.deps/host-v1/d/"),
         "ABI_INCOMPATIBLE", "abi", "wrong ABI contract origin")


def check_compile(receipt: dict, paths: dict, target: str) -> None:
    files, units = receipt["files"], receipt["compile"]
    need(isinstance(units, list) and units, "SCHEMA", "compile", "no compile rows")
    observed, compiled = {}, set()
    for row in units:
        fields(row, "tu object headers flags", "compile")
        obj, tu, headers, flags = row["object"], row["tu"], row["headers"], row["flags"]
        need(tu not in observed and obj not in compiled and files.get(obj, {}).get("role") == "object",
             "COMPILE_GRAPH", str(tu), "duplicate unit/object or missing declared output")
        if tu.startswith("work:generated/"):
            need(tu.removeprefix("work:generated/") in receipt["generated"]["tus"],
                 "COMPILE_GRAPH", tu, "generated source not in deterministic list")
        else:
            need(target == "full_package" and files.get(tu, {}).get("role") == "source"
                 and tu.startswith("project:src/"), "COMPILE_GRAPH", tu, "unknown compile source")
        need(isinstance(headers, list) and headers and headers == sorted(set(headers))
             and all(files.get(h, {}).get("role") in {"header", "abi"} for h in headers),
             "COMPILE_GRAPH", tu, "missing, duplicate or unpinned compiler header")
        need(isinstance(flags, list) and flags[:len(POLICY)] == POLICY
             and all(re.fullmatch(r"(-std=(gnu17|gnu11|gnu\+\+17)|-Werror=implicit-function-declaration|-D__SWITCH__)",
                                  token) for token in flags[len(POLICY):]),
             "FLAGS_INCOMPATIBLE", tu, "incompatible A57/TLS/strict FP profile or unsupported extra flag")
        with paths[obj].open("rb") as stream:
            elf_header(stream.read(64), 1)
        observed[tu] = obj
        compiled.add(obj)
    need(list(observed) == sorted(observed), "COMPILE_GRAPH", "compile", "noncanonical compile order")
    if target == "full_package":
        wanted = {f"work:generated/{p}" for p in receipt["generated"]["tus"]}
        need(wanted <= observed.keys(), "COMPILE_GRAPH", "compile", "partial generated coverage is not a package")


def check_package(receipt: dict, roots: dict, paths: dict) -> None:
    link, files, shaders = receipt["link"], receipt["files"], receipt["shaders"]
    fields(link, "elf map nro inputs flags buildId", "link")
    need(link["flags"] == ["-specs=sdk:libnx/switch.specs", "-Wl,-Map,$map", "-ldeko3d", "-lnx"],
         "FLAGS_INCOMPATIBLE", "link", "expected Switch specs and deko3d/libnx v1 policy")
    need(files.get("sdk:libnx/switch.specs", {}).get("role") == "spec"
         and files.get("sdk:libnx/switch.ld", {}).get("role") == "spec",
         "MAP_GRAPH", "link", "unlocked link specs/script")
    for name in ("elf", "map", "nro"):
        need(files.get(link[name], {}).get("role") == name, "MISSING_DEPENDENCY", name, "required artifact not pinned")
    keys = link["inputs"]
    need(isinstance(keys, list) and keys == sorted(set(keys)) and all(
        files.get(k, {}).get("role") in {"object", "archive", "startup"} for k in keys)
         and {r["object"] for r in receipt["compile"]} <= set(keys),
         "MAP_GRAPH", "link", "link inputs are not the complete admitted set")
    elf, map_path, nro = (paths[link[k]] for k in ("elf", "map", "nro"))
    raw = bounded(elf)
    build_id, loads, anchors = linked_elf(raw)
    need(link["buildId"] == build_id.hex(), "ELF_ID", "link", "ELF build ID differs from receipt")
    verify_map(bounded(map_path, 64 * 1024**2).decode("utf-8"), roots["work"], elf,
               {paths[k] for k in keys}, anchors)
    linked_nro(raw, bounded(nro), build_id, loads)
    found, stages = set(), set()
    for shader in shaders:
        fields(shader, "artifact source tool stage flags layout", "shaders")
        key, src, tool, stage = (shader[k] for k in ("artifact", "source", "tool", "stage"))
        need(files.get(key, {}).get("role") == "shader" and key not in found
             and files.get(src, {}).get("role") == "source"
             and files.get(tool, {}).get("role") == "tool" and tool.startswith("sdk:")
             and paths[tool].stem == "uam"
             and type(stage) is int and stage in (0, 1)
             and shader["flags"] == ["-s", ("vert", "frag")[stage], "-o", "$dksh", "$source"]
             and digest_ok(shader["layout"]), "DKSH_FORMAT", "shaders", "invalid shader provenance")
        dksh(bounded(paths[key], 64 * 1024**2), stage)
        found.add(key)
        stages.add(stage)
    need(stages == {0, 1}, "DKSH_FORMAT", "shaders", "missing base vertex/fragment DKSH")


def verify_receipt(receipt: dict, roots: dict[str, Path], lock: dict, *,
                   disc: Path | None, already_identified: bool = False) -> dict:
    fields(receipt, "schemaVersion stage backend source input toolchain abi generated files compile link shaders graphSha256",
           "manifest")
    target = receipt["stage"]
    need(type(receipt["schemaVersion"]) is int and receipt["schemaVersion"] == 1
         and target in ("partial_compile", "full_package"), "SCHEMA", "manifest", "unknown version or stage")
    need(receipt["backend"] == "deko3d-only", "BACKEND_INCOMPATIBLE", "backend", "not the approved target")
    pin = lock["disc"]
    need(receipt["input"] == code_pin(pin), "INPUT_PIN_MISMATCH", "input", "not the pinned GameCube ISO/DOL identity")
    need(receipt["graphSha256"] == digest({k: v for k, v in receipt.items() if k != "graphSha256"}),
         "GRAPH_MISMATCH", "manifest", "receipt digest differs")
    paths = verify_files(receipt, roots)
    fields(receipt["source"], "commit dirtyScope dirtySha256", "source")
    need(receipt["source"] == git_identity(roots["project"], receipt["files"]),
         "SOURCE_CHANGED", "source", "commit or active project inputs differ")
    check_toolchain(receipt, paths)
    check_abi(receipt, target)
    check_generated(receipt, roots, {f["path"]: f for f in lock["files"]})
    check_compile(receipt, paths, target)
    if target == "full_package":
        check_package(receipt, roots, paths)
    else:
        need(receipt["link"] is None and receipt["shaders"] == []
             and all(v["role"] not in {"elf", "map", "nro", "shader"} for v in receipt["files"].values()),
             "STAGE_MISMATCH", "manifest", "partial compile receipt cannot carry package artifacts")
    dol = (roots["project"] / DOL_PATH.relative_to(ROOT)).resolve()
    need(dol == roots["project"].resolve() / DOL_PATH.relative_to(ROOT) and dol.is_file()
         and dol.stat().st_size == pin["dolBytes"] and file_sha256(dol) == pin["dolSha256"],
         "DOL_HASH_MISMATCH", "input", "shared derived DOL missing or differs from the accepted disc")
    if not already_identified:
        need(disc is not None, "MISSING_DEPENDENCY", "input", "supply the owned ISO/GCM")
        try:
            identify(disc, pin)
        except (InputError, OSError) as error:
            raise Rejection("DISC_VERIFY_FAILED", "input", str(error)) from error
    return {"status": "PASS", "stage": target, "graphSha256": receipt["graphSha256"],
            "generatedTUs": len(receipt["generated"]["tus"]), "compiledTUs": len(receipt["compile"]),
            "artifacts": {k: v["sha256"] for k, v in receipt["files"].items()
                          if v["role"] in {"object", "elf", "map", "nro", "shader"}},
            "executed": False, "fullBuild": target == "full_package"}


def roots_for(path: Path, sdk: Path) -> dict[str, Path]:
    work = path.resolve().parent
    need(work.is_relative_to(ROOT / "build/nx-m0") or work.is_relative_to(ROOT / "build/nx"),
         "WORKSPACE_SEPARATION", "manifest", "manifest must belong to an ignored NX build slot")
    need(not sdk.resolve().is_relative_to(ROOT), "WORKSPACE_SEPARATION", "sdk",
         "SDK must be an explicit installed toolchain outside the checkout")
    return {"project": ROOT, "work": work, "sdk": sdk.resolve(),
            "python": Path(sys.executable).resolve().parent}


def emit_error(error: Exception) -> int:
    if isinstance(error, Rejection):
        detail = {"code": error.code, "where": error.where, "detail": error.detail}
    else:
        code = ("MISSING_DEPENDENCY" if isinstance(error, FileNotFoundError) else
                "COMMAND_FAILED" if isinstance(error, subprocess.SubprocessError) else "INVALID_RECEIPT")
        detail = {"code": code, "where": "receipt", "detail": str(error)}
    print(json.dumps({"status": "FAIL", "error": detail}, ensure_ascii=True))
    return 2


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("verify",))
    parser.add_argument("--manifest", type=Path, required=True)
    parser.add_argument("--disc", type=Path)
    parser.add_argument("--devkitpro", type=Path, default=Path("C:/devkitPro"))
    args = parser.parse_args()
    try:
        path = args.manifest.resolve()
        roots = roots_for(path, args.devkitpro)
        result = verify_receipt(read_json(path), roots, read_lock(), disc=disc_from(args.disc))
    except (OSError, ValueError, TypeError, KeyError, AttributeError, subprocess.SubprocessError) as error:
        return emit_error(error)
    print(json.dumps(result, ensure_ascii=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
