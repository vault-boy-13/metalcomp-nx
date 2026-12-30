"""M0-only diagnostic: execute a subset of synthetic PPC words through pinned D on Win64."""
from __future__ import annotations

import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from gc_input.identify import ROOT, atomic_json, file_sha256, inside
from host_msvc import detect
from host_sources import preflight, read_lock, validate_entry, verify_blob
from nx.artifact import elf_header
from nx.vectors import SUITE, load_suite, report
from probe_nx import SHIM

# Independently encoded synthetic instructions only; no words from the game ISO/DOL.
def op(primary, a=0, b=0, c=0, low=0):
    return primary << 26 | a << 21 | b << 16 | c << 11 | low


def xo(x, a=3, b=4, c=5, rc=1, oe=0):
    return op(31, a, b, c, x << 1 | oe << 10 | rc)


def spr_insn(x, r, spr):
    return xo(x, r, spr & 31, spr >> 5, 0)


def rotate(sh, mb, me):
    return op(21, 4, 3, sh, mb << 6 | me << 1 | 1)


ONE = {
    "I-ADDIC-WRAP": op(13, 3, 4, low=1),
    "I-ADDC-SO-PRESERVE": xo(10),
    "I-ADDE-CARRY": xo(138), "I-ADDE-WITHOUT-CARRY": xo(138),
    "I-ADDO-OVERFLOW": xo(266, oe=1), "I-ADDO-STICKY-SO": xo(266, oe=1),
    "I-SUBFC-NOBORROW": xo(8), "I-SUBFC-BORROW": xo(8), "I-SUBFE-BORROW-IN": xo(136),
    "I-EXTSB-SIGN": xo(954, 4, 3, 0), "I-EXTSH-SIGN": xo(922, 4, 3, 0),
    "I-CNTLZW-ZERO": xo(26, 4, 3, 0), "I-MULLW-WRAP": xo(235),
    "I-DIVW-NEGATIVE": xo(491), "I-DIVWU-HIGH": xo(459),
    "I-CMP-SIGNED": xo(0, 0, rc=0), "I-CMP-UNSIGNED": xo(32, 0, rc=0),
    "I-ROT-ZERO": rotate(0, 0, 31), "I-ROT31": rotate(31, 0, 31),
    "I-ROT-MASK-WRAP": rotate(0, 28, 3),
    "I-SLW-32": xo(24, 4, 3), "I-SRW-63": xo(536, 4, 3),
    "I-SRAW-NEG-DROPPED": xo(792, 4, 3), "I-SRAW-NEG-EXACT": xo(792, 4, 3),
    "I-SRAW-32": xo(792, 4, 3), "I-SRAW-0": xo(792, 4, 3),
    "M-BE8-ZERO": op(34, 3, 4), "M-BE16-ZERO": op(40, 3, 4),
    "M-BE16-SIGN": op(42, 3, 4), "M-BE32": op(32, 3, 4), "M-BE64-LFD": op(50, 1, 4),
    "M-MMIO64-READ": op(50, 1, 4), "M-MMIO64-WRITE": op(54, 1, 4),
    "F-ADD-EXACT": op(63, 1, 2, 3, 21 << 1),
    "F-SIGNED-ZERO": op(63, 1, 2, 3, 21 << 1), "F-POSITIVE-INF": op(63, 1, 2, 3, 21 << 1),
    "F-QNAN-UNORDERED": op(63, 0, 2, 3), "F-NEGZERO-CMP": op(63, 0, 2, 3),
    "P-MERGE01": op(4, 1, 2, 3, 560 << 1), "P-ADD-EXACT": op(4, 1, 2, 3, 21 << 1),
    "Q-LOAD-S8-TWO": op(56, 1, 4), "Q-LOAD-U16-ONE": op(56, 1, 4, low=1 << 15),
    "Q-FLOAT-LOAD": op(56, 1, 4),
}
ENC = {k: (v,) for k, v in ONE.items()} | {
    "I-MTCRF": (op(31, 4, low=(0x81 << 12) | (144 << 1)), xo(19, 3, 0, 0, 0)),
    "I-MTXER": (spr_insn(467, 4, 1), spr_insn(339, 3, 1)),
}
LAYOUT = {
    "context_size": "sizeof(PPCContext)", "context_alignment": "_Alignof(PPCContext)",
    "fpr_size": "sizeof(PPCFpr)", "fpr_alignment": "_Alignof(PPCFpr)",
    "r": "offsetof(PPCContext,r)", "f": "offsetof(PPCContext,f)",
    "ps0": "offsetof(PPCFpr,ps0)", "ps1": "offsetof(PPCFpr,ps1)",
    "cr": "offsetof(PPCContext,cr)", "xer_so": "offsetof(PPCContext,xer_so)",
    "xer_ov": "offsetof(PPCContext,xer_ov)", "xer_ca": "offsetof(PPCContext,xer_ca)",
    "xer_bc": "offsetof(PPCContext,xer_bc)", "lr": "offsetof(PPCContext,lr)",
    "ctr": "offsetof(PPCContext,ctr)", "fpscr": "offsetof(PPCContext,fpscr)",
    "msr": "offsetof(PPCContext,msr)", "gqr": "offsetof(PPCContext,gqr)", "spr": "offsetof(PPCContext,spr)",
    "entry_size": "sizeof(PPCFuncEntry)", "entry_alignment": "_Alignof(PPCFuncEntry)",
    "entry_fn": "offsetof(PPCFuncEntry,fn)", "pointer": "sizeof(void*)", "long": "sizeof(long)",
    "float": "sizeof(float)", "double": "sizeof(double)"
}

C = r'''
#include <stddef.h>
#include <stdio.h>
#include <setjmp.h>
#include "ppc_funcs.h"

static PPCContext ctx;
static jmp_buf bailout;
static const char *fault;
static u8 backing[4096], before[4096];
u8 *g_mem = backing;
u32 g_poll_countdown;
static u32 return_words[2];
static unsigned event_count;
static struct { const char *op; u32 ea, word; } events[8];

static u32 mmio(const char *op, u32 ea, u32 word) {
    if (event_count >= 8) { fault="MOCK_EVENT_OVERFLOW"; longjmp(bailout,1); }
    events[event_count].op=op; events[event_count].ea=ea; events[event_count++].word=word;
    return word;
}
u32 mmio_read32(u32 ea) { return mmio("read",ea,return_words[(ea>>2)&1]); }
void mmio_write32(u32 ea,u32 v) { (void)mmio("write",ea,v); }
u8 mmio_read8(u32 ea) { (void)ea; fault="MOCK_WIDTH"; longjmp(bailout,1); }
u16 mmio_read16(u32 ea) { (void)ea; fault="MOCK_WIDTH"; longjmp(bailout,1); }
void mmio_write8(u32 ea,u8 v) { (void)ea; (void)v; fault="MOCK_WIDTH"; longjmp(bailout,1); }
void mmio_write16(u32 ea,u16 v) { (void)ea; (void)v; fault="MOCK_WIDTH"; longjmp(bailout,1); }
void ppc_unimplemented(PPCContext *c,u32 pc,u32 inst) {
    (void)c; (void)pc; (void)inst; fault="D_UNSUPPORTED"; longjmp(bailout,1);
}
void ppc_poll(PPCContext *c) { (void)c; fault="UNEXPECTED_POLL"; longjmp(bailout,1); }
void ppc_call_indirect(PPCContext *c,u32 t) { (void)c; (void)t; fault="UNEXPECTED_INDIRECT"; longjmp(bailout,1); }

static void reset(void) {
    memset(&ctx,0,sizeof(ctx)); memset(backing,0,sizeof(backing));
    fault=NULL; event_count=0; return_words[0]=0; return_words[1]=0;
}
static void finish(void) {
    printf("},\"writes\":[");
    const char *sep = "";
    for (unsigned i=0;i<sizeof(backing);++i) if (before[i]!=backing[i]) {
        printf("%s{\"ea\":\"%08x\",\"bytes\":\"%02x\"}",sep,i,(unsigned)backing[i]); sep=",";
    }
    printf("],\"io\":[");
    for (unsigned i=0;i<event_count;++i) {
        printf("%s{\"op\":\"%s\",\"ea\":\"%08x\",\"bytes\":4,\"bits\":\"%08x\"}",
               i?",":"",events[i].op,events[i].ea,events[i].word);
    }
    printf("],\"error\":");
    if (fault) printf("\"%s\"",fault); else printf("null");
    printf("}\n");
}
'''


def setup(c):
    expr = ["reset();"]
    s, ident = c["initial"], c["id"]
    for k, v in s.items():
        if k == "r3" and ident.startswith("M-MMIO64"):
            continue  # 64-bit transfer projection is FPR bits, not a GPR
        if k.startswith("r") and k[1:].isdigit():
            expr += [f"ctx.r[{k[1:]}]=0x{v}u;"]
        elif k.startswith("f") and "." in k:
            register, lane = k[1:].split(".")
            expr += [f"ctx.f[{register}].ps{lane}=u2d(0x{v}ull);"]
        elif k == "gqr0":
            expr += [f"ctx.gqr[0]=0x{v}u;"]
        elif k == "cr0":
            expr += [f"ctx.cr[0]=0x{v};"]
        elif k == "cr":
            expr += [f"set_cr_masked(&ctx,0x{v}u,255);"]
        elif k == "xer":
            expr += [f"set_xer(&ctx,0x{v}u);"]
        elif k == "fpscr":
            expr += [f"ctx.fpscr=0x{v}u;"]
        elif k == "ram":
            for a, raw in v.items():
                expr += [f"backing[{int(a,16)+i}]=0x{byte:02x};" for i,byte in enumerate(bytes.fromhex(raw))]
        else:
            raise ValueError(f"unhandled initial field: {k}")
    if ident.startswith("M-MMIO64"):
        expr += [f"ctx.r[4]=0x{c['access']['ea']}u;"]
        if ident.endswith("READ"):
            expr += [f"return_words[{i}]=0x{w}u;" for i,w in enumerate(c["inputs"]["words"])]
        else:
            expr += [f"ctx.f[1].ps0=u2d(0x{s['r3']}ull);"]
    return expr + ["memcpy(before,backing,sizeof(backing));"]


def result_expr(key, ident):
    if ident.startswith("M-MMIO64") and key == "r3":
        return "%016llx", "(unsigned long long)d2u(ctx.f[1].ps0)"
    if key.startswith("r") and key[1:].isdigit():
        return "%08x", "ctx.r[" + key[1:] + "]"
    if key.startswith("f") and "." in key:
        r, lane = key[1:].split(".")
        return "%016llx", f"(unsigned long long)d2u(ctx.f[{r}].ps{lane})"
    return {"cr0":("%x","(unsigned)ctx.cr[0]"), "cr":("%08x","get_cr(&ctx)"),
            "xer":("%08x","get_xer(&ctx)"), "fpscr":("%08x","ctx.fpscr")}[key]


def make_driver(positions, selected):
    scale = ", ".join(f"{2.0**(i if i<32 else i-64):.17g}" for i in range(64))
    lines = [C, "const double g_gqr_scale[64]={" + scale + "};",
             '#if defined(__GNUC__)\n__attribute__((section(".m0layout"),used))\n#endif',
             "const unsigned m0_layout[]={" + ",".join(LAYOUT.values()) + "};",
             "int main(void) {",
             '  printf("{\\"layout\\":[");',
             '  for(unsigned i=0;i<sizeof(m0_layout)/sizeof(*m0_layout);++i)'
             ' printf("%s%u", i?",":"", m0_layout[i]);',
             '  printf("]}\\n");']
    for c in selected:
        ident = c["id"]
        lines += ["  " + x for x in setup(c)]
        lines += [f"  if(setjmp(bailout)==0) f_{positions[ident]:08X}(&ctx);",
                  f'  printf("{{\\"id\\":\\"{ident}\\",\\"state\\":{{");',
                  "  if(fault==NULL) {"]
        for i,k in enumerate(c["expected"]["state"]):
            form, value = result_expr(k, ident)
            sep = "," if i else ""
            lines += [f'    printf("{sep}\\"{k}\\":\\"{form}\\"",{value});']
        lines += ["  }", "  finish();"]
    lines += ["  return 0;", "}"]
    return "\n".join(lines)+"\n"


def make_input(work, selected):
    pos, code, symbols = {}, bytearray(), []
    start = 0x80004000
    for i,c in enumerate(selected):
        ident = c["id"]
        addr = start + len(code)
        words = (*ENC[ident], 0x4e800020)  # leaf blr
        code += struct.pack(f">{len(words)}I", *words)
        pos[ident] = addr
        symbols.append(f"fixture_{i} = .text:0x{addr:08X}; // type:function size:0x{len(words)*4:X}")
    dol = bytearray(256)
    for off, value in ((0,256),(0x48,start),(0x90,len(code)),(0xe0,start)):
        struct.pack_into(">I",dol,off,value)
    (work / "synthetic.dol").write_bytes(dol+code)
    (work / "synthetic-symbols.txt").write_text("\n".join(symbols)+"\n", encoding="ascii", newline="\n")
    return pos


def execute(sdk):
    preflight()
    suite = load_suite()
    selected = [c for c in suite["cases"] if c["id"] in ENC]
    if len(selected) != len(ENC) or any(c["pending"] or c["expected"]["writes"] for c in selected):
        raise ValueError("the narrow capture measures only the selected complete/no-RAM-write projections")
    lock = read_lock()
    rows = {r["path"]:r for r in lock["files"]}
    required = ("d/recomp/gen.py","d/runtime/ppc.h")
    paths = {}
    for key in required:
        p = validate_entry(rows[key])
        verify_blob(rows[key],p.read_bytes())
        paths[key] = p
    base = inside(ROOT / "build/nx-m0")
    base.mkdir(exist_ok=True,parents=True)
    work = inside(Path(tempfile.mkdtemp(prefix="reference-",dir=base)),base)
    print(work.relative_to(ROOT),flush=True)
    os.environ["TEMP"] = os.environ["TMP"] = str(work)
    commands = []
    def run(argv,env=None):
        argv = list(map(str,argv))
        result = subprocess.run(argv,cwd=work,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=120)
        output = result.stdout.decode("utf-8",errors="replace").replace("\r","")
        commands.append({"args":argv,"status":result.returncode,"log":output})
        atomic_json(work/"commands.json",commands)
        if result.returncode:
            raise ValueError(f"{argv[0]} returned {result.returncode}: {output[:2000]}")
        return output

    positions = make_input(work,selected)
    run([sys.executable,"-I","-B","-X","utf8",paths["d/recomp/gen.py"],
         "synthetic.dol","synthetic-symbols.txt","generated","--chunk","400"])
    (work/"driver.c").write_text(make_driver(positions,selected),encoding="ascii",newline="\n")
    ppc = paths["d/runtime/ppc.h"].parent
    gen = "generated/ppc_funcs_000.c"
    cl, _, host_env, tool = detect(lock["windows"])
    flags = ["/nologo","/TC","/std:c17","/fp:strict","/W4",f"/I{ppc}","/Igenerated"]
    win_layouts, observations = {}, {}
    for phase, opt in (("host_o0","/Od"),("host_o2","/O2")):
        objdir = work / phase
        objdir.mkdir()
        executable = objdir / "vectors.exe"
        run([cl,*flags,opt,f"/Fo{objdir}{os.sep}",f"/Fe{executable}","driver.c",gen],host_env)
        result = [json.loads(line) for line in run([executable],host_env).splitlines()]
        win_layouts[phase] = dict(zip(LAYOUT,result.pop(0)["layout"],strict=True))
        mapped = {r.pop("id"):r for r in result}
        if len(mapped) != len(selected) or set(mapped) != set(ENC):
            raise ValueError("C harness did not emit exactly the selected IDs")
        evidence = {"phase":phase,"suiteSha256":file_sha256(SUITE),
                    "artifactSha256":file_sha256(executable), "adapter":"pinned-D synthetic emitter/Win64 read-only probe",
                    "observations":mapped}
        atomic_json(work/f"{phase}-observed.json",evidence)
        atomic_json(work/f"{phase}-comparison.json",report(suite,evidence))
        observations[phase] = evidence

    gcc = sdk / "devkitA64/bin/aarch64-none-elf-gcc.exe"
    objcopy = sdk / "devkitA64/bin/aarch64-none-elf-objcopy.exe"
    (work/"intrinsics-probe.h").write_text(SHIM,encoding="ascii",newline="\n")
    arm_flags = ["-O2","-std=gnu17","-mcpu=cortex-a57","-mtp=soft","-fPIE","-fno-fast-math",
                 "-ffp-contract=off","-fno-strict-aliasing","-fwrapv","-Werror=implicit-function-declaration",
                 "-I",ppc,"-I","generated","-include","intrinsics-probe.h"]
    built = {}
    for source,obj in (("driver.c","driver.a64.o"),(gen,"guest.a64.o")):
        run([gcc,*arm_flags,"-c",source,"-o",obj])
        p = work / obj
        elf_header(p.read_bytes()[:64],1)
        built[obj] = file_sha256(p)
    run([objcopy,"-O","binary","-j",".m0layout","driver.a64.o","layout.bin"])
    layout = dict(zip(LAYOUT,struct.unpack(f"<{len(LAYOUT)}I",(work/"layout.bin").read_bytes()),strict=True))
    artifact = {"method":"synthetic DOL, pinned D emitter and ppc.h, synthetic observer; not the NX runtime",
                "work":work.relative_to(ROOT).as_posix(), "vectorIds":sorted(ENC), "count":len(ENC),
                "inputs":{p:rows[p]["sha256"] for p in paths}, "hostToolchain":tool["banners"],
                "armCompiler":run([gcc,"-dumpfullversion"]).strip(),
                "hostLayout":win_layouts, "a64LayoutCompiled":layout, "armObjects":built,
                "armExecution":"NOT TESTED"}
    # A single per-case table keeps compared host evidence and cross-compilation distinct.
    final = report(suite)
    for phase, e in observations.items():
        section = report(suite,e)
        final["summary"][phase] = section["summary"][phase]
        for row, obs in zip(final["cases"],section["cases"],strict=True):
            row["runs"][phase] = obs["runs"][phase]
    from collections import Counter
    for row in final["cases"]:
        if row["id"] in ENC:
            row["runs"]["aarch64_compile"] = {"status":"PASS","observed":built,
                                              "reason":"objects only; no link or AArch64 execution"}
    final["summary"]["aarch64_compile"] = dict(Counter(r["runs"]["aarch64_compile"]["status"]
                                                      for r in final["cases"]))
    final["referenceProbe"] = artifact
    final["hostArtifactSHA256"] = {p:e["artifactSha256"] for p,e in observations.items()}
    atomic_json(work/"receipt.json",final)
    print(json.dumps({k:v for k,v in final.items() if k != "cases"},indent=2))
    print("first_host_diff:",next(({"id":r["id"],"phase":p,**r["runs"][p]["firstDiff"]}
                                  for r in final["cases"] for p in observations
                                  if r["runs"][p]["status"]=="FAIL"),None))
    return 2 if any("FAIL" in final["summary"][p] for p in observations) else 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--devkitpro", type=Path, default=Path("C:/devkitPro"))
    raise SystemExit(execute(parser.parse_args().devkitpro))
