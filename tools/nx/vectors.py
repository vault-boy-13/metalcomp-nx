"""Independent BR-03 fixture oracle and exact comparison; not a guest CPU or an NX runtime."""
from __future__ import annotations

import argparse
from collections import Counter
import json
from pathlib import Path
import re
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from gc_input.identify import ROOT, atomic_json, file_sha256

SUITE = ROOT / "tests/nx/guest/vectors.json"
MASK = 2**32 - 1
CA, OV, SO = 2**29, 2**30, 2**31
PHASES = {"host_o0", "host_o2", "aarch64_execute"}


def load_suite(path: Path = SUITE) -> dict:
    def unique(entries):
        result = {}
        for k, v in entries:
            if k in result:
                raise ValueError(f"duplicate JSON key {k}")
            result[k] = v
        return result

    data = json.loads(path.read_bytes(), object_pairs_hook=unique)
    if data["schemaVersion"] != 1 or not data["cases"]:
        raise ValueError("unrecognized/empty vector suite")
    ids = set()
    for c in data["cases"]:
        if (set(c) != {"id", "group", "scope", "kind", "instructions", "initial", "access", "inputs",
                       "expected", "source", "pending", "model"}
                or not re.fullmatch(r"[A-Z][A-Za-z0-9-]+", c["id"]) or c["id"] in ids
                or c["scope"] not in ("current", "later") or c["kind"] not in ("isa", "nx-policy")
                or not c["instructions"] or c["source"][0] not in data["sources"]
                or (c["expected"] is None) != bool(c["pending"])):
            raise ValueError(f"invalid or ambiguous vector {c.get('id')}")
        ids.add(c["id"])
        if c["access"] is not None and (
            set(c["access"]) != {"ea", "bytes"} or not re.fullmatch(r"[0-9a-f]{8}", c["access"]["ea"])
            or c["access"]["bytes"] not in (1, 2, 4, 8)
        ):
            raise ValueError(f"invalid access in {c['id']}")
        if c["expected"] is not None:
            e = c["expected"]
            if set(e) != {"state", "writes", "io", "error"} or not isinstance(e["state"], dict):
                raise ValueError(f"invalid comparison projection in {c['id']}")
            if any(not isinstance(bits, str) or not re.fullmatch(r"[0-9a-f]+", bits)
                   for bits in e["state"].values()):
                raise ValueError(f"noncanonical state bits in {c['id']}")
            for write in e["writes"]:
                if set(write) != {"ea", "bytes"} or not re.fullmatch(r"[0-9a-f]{8}", write["ea"]) or not re.fullmatch(
                    r"(?:[0-9a-f]{2})+",write["bytes"]
                ):
                    raise ValueError(f"invalid ordered RAM write in {c['id']}")
            for event in e["io"]:
                if (set(event) != {"op", "ea", "bytes", "bits"} or event["op"] not in {"read", "write"}
                    or not re.fullmatch(r"[0-9a-f]{8}", event["ea"]) or event["bytes"] not in (1, 2, 4)
                    or not re.fullmatch(rf"[0-9a-f]{{{event['bytes'] * 2}}}", event["bits"])):
                    raise ValueError(f"invalid ordered MMIO event in {c['id']}")
    return data


def out(state=None, writes=None, io=None, error=None):
    return {"state": {} if state is None else state, "writes": [] if writes is None else writes,
            "io": [] if io is None else io, "error": error}


def signed(v: int, n: int = 32) -> int:
    return v - (2**n if v >= 2**(n - 1) else 0)


def hx(v: int, w: int = 8) -> str:
    return f"{v % (16**w):0{w}x}"


def integer(c):
    op, s, inputs = c["model"], c["initial"], c["inputs"]
    g = lambda k: int(s.get(k, "0"), 16)
    a, b, xer = g("r4"), g("r5"), g("xer")
    if op == "mtcrf":
        old, new = s["cr"], s["r4"]
        changed = "".join(new[i] if inputs["mask"] & (128 >> i) else old[i] for i in range(8))
        return out({"r3": changed, "cr": changed})
    if op == "mtxer":
        val = hx(a & (CA | OV | SO | 127))
        return out({"xer": val, "r3": val})
    if op in ("cmpw", "cmplw"):
        l, r = (signed(a), signed(b)) if op == "cmpw" else (a, b)
        cr = (8 if l < r else 4 if l > r else 2) | bool(xer & SO)
        return out({"cr0": hx(cr, 1), "xer": hx(xer)})
    match op:
        case "addic" | "addc" | "adde" | "addo":
            right = inputs["imm"] % (2**32) if op == "addic" else b
            exact = a + right + (1 if op == "adde" and xer & CA else 0)
            if op != "addo":
                xer = (xer & ~CA) | (CA if exact > MASK else 0)
            else:
                overflow = not -(2**31) <= signed(a) + signed(b) < 2**31
                xer = (xer & ~OV) | (OV | SO if overflow else 0)
        case "subfc" | "subfe":
            exact = b - a - (1 if op == "subfe" and not xer & CA else 0)
            xer = (xer & ~CA) | (CA if exact >= 0 else 0)
        case "extsb" | "extsh":
            w = 8 if op == "extsb" else 16
            exact = signed(a % (2**w), w)
        case "mullw":
            exact = signed(a) * signed(b)
        case "divw" | "divwu":
            n, d = (signed(a), signed(b)) if op == "divw" else (a, b)
            exact = (abs(n) // abs(d)) * (-1 if (n < 0) != (d < 0) else 1)
        case "cntlzw":
            exact = 32 - a.bit_length()
        case "rotate":
            at = inputs["sh"]
            bit_text = f"{a:032b}"
            bit_text = bit_text[at:] + bit_text[:at]
            mb, me = inputs["mb"], inputs["me"]
            keep = lambda i: (mb <= i <= me) if mb <= me else (i >= mb or i <= me)
            exact = int("".join(bit if keep(i) else "0" for i, bit in enumerate(bit_text)), 2)
        case "slw" | "srw":
            sh = b % 64
            exact = a * 2**sh if op == "slw" else a // 2**sh
        case "sraw":
            sh = b % 64
            exact, leftover = divmod(signed(a), 2**sh)
            xer = (xer & ~CA) | (CA if signed(a) < 0 and leftover else 0)
        case _:
            raise ValueError(f"no integer formula for {op}")
    exact %= 2**32
    cr = (2 if exact == 0 else 8 if exact & SO else 4) | bool(xer & SO)
    return out({"r3": hx(exact), "xer": hx(xer), "cr0": hx(cr, 1)})


def normalize_ram(ea, n, inputs):
    if n > 2**32 - ea:
        return None, "BUS_WRAP"
    if inputs.get("region_fixture") == "adjacent-mixed-4-4":
        if ea == 0x90000000 and n > 4:
            return None, "BUS_MIXED_DOMAIN"
        raise ValueError("fixture accesses another range")
    if 0x80000000 <= ea < 0x81800000:
        address = ea - 0x80000000
    elif 0xc0000000 <= ea < 0xc1800000:
        address = ea - 0xc0000000
    elif inputs.get("physical") and 0 <= ea < 0x1800000:
        address = ea
    else:
        return None, "BUS_ADDRESS"
    return (address, None) if n <= 0x1800000 - address else (None, "BUS_RANGE")


def read_ram(initial, ea, n):
    memory = {}
    for address, values in initial.get("ram", {}).items():
        memory.update({int(address, 16) + off: byte for off, byte in enumerate(bytes.fromhex(values))})
    return bytes(memory[ea + i] for i in range(n))


def memory(c):
    op, s, inputs = c["model"], c["initial"], c["inputs"]
    a, n = int(c["access"]["ea"], 16), c["access"]["bytes"]
    if op in {"mmio64read", "mmio64write"}:
        val = "".join(inputs["words"]) if op == "mmio64read" else s["r3"]
        io = [{"op": op[6:], "ea": hx(a + 4*i), "bytes": 4, "bits": val[8*i:8*(i+1)]} for i in range(2)]
        return out({"r3": val}, io=io)
    ea, error = normalize_ram(a, n, inputs)
    target = inputs.get("target", "r3")
    if error:
        return out({target:s[target]} if op == "writebe" and target in s and target == "r3" else {}, error=error)
    if op == "readbe":
        bits = int.from_bytes(read_ram(s, ea, n), "big", signed=inputs.get("signed", False))
        result = {target: hx(bits, max(8, 2*n))}
        if "keep" in inputs:
            name = inputs["keep"]
            result[name] = s[name]
        return out(result)
    bits = int(s[target], 16) % (2**(8*n))
    b = bits.to_bytes(n, "big")
    return out({target: s[target]}, writes=[{"ea": hx(ea), "bytes": b.hex()}])


def branch(c):
    op, s, inputs = c["model"], c["initial"], c["inputs"]
    if op == "dispatch":
        result = {k: v for k, v in s.items() if k in {"pc", "lr", "ctr"}}
        dest = inputs["target"]
        if int(dest, 16) % 4:
            return out(result, error="UNALIGNED_TARGET")
        if "entry" in inputs and inputs["entry"] != inputs["module"]:
            return out(result, error="STALE_REL_GENERATION")
        if dest not in inputs["entries"]:
            return out(result, error="UNMAPPED_ENTRY")
        result["pc"] = dest
        return out(result)
    pc, ctr, lr = (int(s[k], 16) for k in ("pc", "ctr", "lr"))
    nia = pc + 4
    if op == "bl":
        nia, lr = pc + inputs["disp"], pc + 4
    elif op == "bdnz":
        ctr = (ctr - 1) & MASK
        if ctr:
            nia = pc + inputs["disp"]
    elif op == "beq" and int(s["cr0"], 16) & 2:
        nia = pc + inputs["disp"]
    elif op in ("bctrl", "blrl"):
        nia, lr = (ctr if op == "bctrl" else lr) & ~3, pc + 4
    return out({"pc": hx(nia), "lr": hx(lr), "ctr": hx(ctr)})


def f64(bits: str):
    return struct.unpack(">d", bytes.fromhex(bits))[0]


def fbits(value: float):
    return struct.pack(">d", value).hex()


def fprf(bits: str):
    x = int(bits, 16)
    e, frac, negative = ((x >> 52) & 2047), (x & (2**52 - 1)), x >> 63
    if e == 2047:
        return 0x11 if frac else (9 if negative else 5)
    if e == 0:
        return (0x18 if negative else 0x14) if frac else (0x12 if negative else 2)
    return 8 if negative else 4


def fp(c):
    op, s = c["model"], c["initial"]
    if op == "merge01":
        return out({"f1.0":s["f2.0"], "f1.1":s["f3.1"], "fpscr":s["fpscr"]})
    a, b = f64(s["f2.0"]), f64(s["f3.0"])
    if op == "fcmpu":
        cr = 1 if a != a or b != b else (8 if a < b else 4 if a > b else 2)
        return out({"cr0":hx(cr, 1), "fpscr":hx(cr << 12)})
    lower = fbits(a + b)
    # Only the explicitly finite/exact synthetic fadd/ps_add, signed zero, infinity cases.
    upper = fbits(f64(s["f2.1"]) + f64(s["f3.1"])) if op == "psadd" else s["f1.1"]
    return out({"f1.0":lower, "f1.1":upper, "fpscr":hx(fprf(lower) << 12)})


def psq(c):
    op, s, inputs = c["model"], c["initial"], c["inputs"]
    a, n = int(c["access"]["ea"], 16), c["access"]["bytes"]
    ea, error = normalize_ram(a, n, inputs)
    assert error is None
    load = op == "psqload"
    gx = int(s["gqr0"], 16) >> (16 if load else 0)
    mode, scale = gx & 7, signed((gx >> 8) & 63, 6)
    count = 1 if inputs["w"] else 2
    lane_bytes = {0:4, 4:1, 5:2, 6:1, 7:2}[mode]
    assert n == count * lane_bytes
    if load:
        src = read_ram(s, ea, n)
        val = []
        for i in range(count):
            lane = src[i*lane_bytes:(i+1)*lane_bytes]
            val.append(struct.unpack(">f", lane)[0] if mode == 0 else
                       int.from_bytes(lane, "big", signed=mode in (6, 7)) * 2.0**(-scale))
        if count == 1:
            val.append(1.0)
        return out({"f1.0":fbits(val[0]), "f1.1":fbits(val[1])})
    raw = b""
    for i in range(count):
        v = f64(s[f"f1.{i}"])
        if mode == 0:
            raw += struct.pack(">f", v)
        else:
            width, negative = 8*lane_bytes, mode in (6, 7)
            lower = -2**(width-1) if negative else 0
            upper = 2**(width-int(negative)) - 1
            q = max(lower, min(upper, int(v * 2.0**scale)))
            raw += q.to_bytes(lane_bytes, "big", signed=negative)
    return out(writes=[{"ea":hx(ea), "bytes":raw.hex()}])


def oracle(c):
    model = c["model"]
    if model is None:
        return None
    if c["group"] in ("integer", "cr-xer", "shift-rotate"):
        return integer(c)
    if c["group"] == "memory":
        return memory(c)
    if c["group"] == "control-flow":
        return branch(c)
    if c["group"] in ("fp", "paired"):
        return fp(c)
    if c["group"] == "psq-gqr":
        return psq(c)
    raise ValueError(f"undefined independent model: {c['id']}")


def first_difference(expected, got, path="$"):
    if type(expected) is not type(got):
        return {"field": path, "expected": expected, "observed": got}
    if isinstance(expected, dict):
        for k in expected:
            if k not in got:
                return {"field": f"{path}.{k}", "expected": expected[k], "observed": None, "reason": "missing"}
            if diff := first_difference(expected[k], got[k], f"{path}.{k}"):
                return diff
        for k in got:
            if k not in expected:
                return {"field": f"{path}.{k}", "expected": None, "observed": got[k], "reason": "extra"}
    elif isinstance(expected, list):
        for i, (e, g) in enumerate(zip(expected, got)):
            if diff := first_difference(e, g, f"{path}[{i}]"):
                return diff
        if len(expected) != len(got):
            return {"field": path + ".length", "expected": len(expected), "observed": len(got)}
    elif expected != got:
        return {"field": path, "expected": expected, "observed": got}
    return None


def compare(c, observed):
    if c["expected"] is None:
        return {"status": "BLOCKED", "observed": observed, "reason": c["pending"]}
    if observed is None:
        return {"status": "NOT TESTED", "observed": None}
    delta = first_difference(c["expected"], observed)
    return {"status": "FAIL" if delta else "PASS", "observed": observed, "firstDiff": delta}


def report(suite: dict, execution: dict | None = None) -> dict:
    if execution is not None and (
        execution["phase"] not in PHASES or execution["suiteSha256"] != file_sha256(SUITE)
        or not re.fullmatch(r"[a-f0-9]{64}", execution.get("artifactSha256", ""))
        or not execution.get("adapter")
        or not set(execution["observations"]) <= {c["id"] for c in suite["cases"]}
        or any(v is None or not isinstance(v, dict) for v in execution["observations"].values())
    ):
        raise ValueError("observation envelope has a foreign suite/ID/phase or missing artifact/adapter evidence")
    rows = []
    for c in suite["cases"]:
        row = {k: c[k] for k in ("id", "group", "scope", "kind", "instructions", "initial", "access",
                                 "inputs", "expected", "source")}
        row["runs"] = {"independent_math":compare(c, oracle(c)),
                       "host_o0":compare(c, None), "host_o2":compare(c, None),
                       "aarch64_compile":{"status":"NOT TESTED", "observed":None,
                                          "reason":"NX vector harness not implemented"},
                       "aarch64_execute":compare(c, None)}
        if execution and c["id"] in execution["observations"]:
            row["runs"][execution["phase"]] = compare(c, execution["observations"][c["id"]])
        rows.append(row)
    summary = {k: dict(Counter(r["runs"][k]["status"] for r in rows)) for k in rows[0]["runs"]}
    info = {k:v for k,v in execution.items() if k != "observations"} if execution else None
    return {"suiteSha256": file_sha256(SUITE), "summary": summary, "externalExecution": info, "cases": rows}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--save", action="store_true", help="save local full per-case receipt")
    parser.add_argument("--observed", type=Path, help="external observation JSON; no execution by this tool")
    parser.add_argument("--require-current", action="store_true", help="require observation for all sourced current vectors")
    args = parser.parse_args()
    suite = load_suite()
    obs = json.loads(args.observed.read_bytes()) if args.observed else None
    if args.require_current and obs is None:
        parser.error("--require-current needs --observed")
    result = report(suite, obs)
    if args.save:
        name = "vectors-" + obs["phase"] if obs else "vectors"
        atomic_json(ROOT / f"reports/nx-m0/{name}.json", result)
    print(json.dumps({k:v for k,v in result.items() if k != "cases"}, indent=2))
    print("first_diff:", next(({"id":r["id"], "phase":phase, **data["firstDiff"]}
                              for r in result["cases"] for phase,data in r["runs"].items()
                              if data["status"] == "FAIL"), None))
    if args.require_current and any(r["scope"] == "current" and r["expected"] is not None
                                    and r["runs"][obs["phase"]]["status"] != "PASS" for r in result["cases"]):
        return 2
    return 2 if any("FAIL" in sums for sums in result["summary"].values()) else 0


if __name__ == "__main__":
    raise SystemExit(main())
