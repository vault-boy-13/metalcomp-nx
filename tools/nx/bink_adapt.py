"""Derive one exact optional GNX Bink RAM hot loop in compiler stdin."""
from hashlib import sha256
import re
from pathlib import Path

TU = "ppc_funcs_020.c"
TU_SHA = "ea6373e7e65006d86c8a6772a74f2c2ee23630c82980147cf9a0c5cf2a0ec025"
BODY_SHA = "0e0aa8ecc7dc99481ed9bcfef1cdd7e4adf1576f176193c5266c5d9b2786bef2"


def prepare_bink_fill(source: Path) -> bytes:
    raw = source.read_bytes()
    if source.name != TU or sha256(raw).hexdigest() != TU_SHA:
        raise ValueError("Pinned Bink fill TU does not match; use scalar baseline")
    s = source.read_text(encoding="utf-8")
    fn = re.search(r"(?m)^void f_8027B7A8\(.*?\{[\s\S]*?^\}", s)
    head = '#include "ppc_funcs.h"'
    at, end = "L_8027B7DC:;", "L_8027B81C:;"
    if not fn or sha256(fn[0].encode("utf-8")).hexdigest() != BODY_SHA or \
       s.count(head) != 1 or any(fn[0].count(x) != 1 or s.count(x) != 1 for x in (at, end)):
        raise ValueError("Pinned Bink fill body or loop anchors do not match")
    prefix = head + """
#include <stdbool.h>
#include <string.h>
#include "bink_fill.h"
extern void nx_note_bink_video_clear(u32 words);
"""
    code = """    if (c->lr == 0x8030AB10u) {
        const u32 original_words = c->ctr;
        if (nx_try_bink_video_clear(c)) {
            nx_note_bink_video_clear(original_words);
            goto L_8027B81C;
        }
    }
"""
    return s.replace(head, prefix, 1).replace(at, code+at, 1).encode("utf-8")


CONVERT_TU = "ppc_funcs_029.c"
CONVERT_TU_SHA = "9ca391a320436e83abca7995bf6a800e005fd69be32a9f2d04fbf5b1c3da4e7b"
CONVERT_BODY_SHA = "f80c7ace049014f7f97b373d5786df41071c1d1b021e571b5f05e71a5b751993"


def bink_convert_loop(source: Path) -> tuple[str, str, str]:
    raw = source.read_bytes()
    if source.name != CONVERT_TU or sha256(raw).hexdigest() != CONVERT_TU_SHA:
        raise ValueError("Pinned Bink image TU does not match; use baseline")
    s = source.read_text(encoding="utf-8")
    fn = re.search(r"(?m)^void f_803790D8\([^\n]*\{[\s\S]*?^\}", s)
    start, end = "L_803791A8:;", "goto L_803791A8; } }"
    if not fn or sha256(fn[0].encode("utf-8")).hexdigest() != CONVERT_BODY_SHA or \
       any(fn[0].count(x) != 1 or s.count(x) != 1 for x in (start, end)):
        raise ValueError("Pinned Bink image loop anchors do not match")
    loop = fn[0][fn[0].index(start):fn[0].index(end)+len(end)]
    native, count = re.subn(r"\b(ld16|ld32|st32)\(", r"nx_bink_\1(", loop)
    if count != 52 or any(loop.count(k+"(") != n for k,n in (("ld16",2),("ld32",42),("st32",8),("PPC_POLL",1))):
        raise ValueError("Unexpected Bink image operation census")
    return s, loop, native


def prepare_bink_convert(source: Path) -> bytes:
    s, loop, native = bink_convert_loop(source)
    head = '#include "ppc_funcs.h"'
    if s.count(head) != 1:
        raise ValueError("Missing pinned Bink image TU header")
    prefix = head + '\n#include <string.h>\n#include "bink_convert.h"\n'
    return s.replace(head, prefix, 1).replace(loop, native, 1).encode("utf-8")


def bink_register_cached_loop(source: Path) -> tuple[str, str, str]:
    _, old, inline = bink_convert_loop(source)
    entry, exit = "L_803791A8:;", "    c->ctr--; if (c->ctr != 0) { { PPC_POLL(c); goto L_803791A8; } }"
    if not old.startswith(entry) or not old.endswith(exit) or old.count("L_803791A8") != 2:
        raise ValueError("Unexpected register-cache loop control")
    body = old[len(entry):-len(exit)]
    if not body.endswith("\n") or re.search(r"\b(goto|return|if|PPC_POLL)\b|c->(?!r\[\d+\])", body):
        raise ValueError("Unexpected control or host state in image loop body")
    registers = sorted(set(map(int,re.findall(r"c->r\[(\d+)\]",body))))
    if len(registers)<15 or any(x>31 for x in registers):
        raise ValueError("Unexpected register-cache register set")
    loads = "".join(f"r{x}=c->r[{x}];" for x in registers)+"ct=c->ctr;"
    stores = "".join(f"c->r[{x}]=r{x};" for x in registers)+"c->ctr=ct;"
    body=re.sub(r"c->r\[(\d+)\]",r"r\1",body)
    body,n=re.subn(r"\b(ld16|ld32|st32)\(",r"NXBC_\1(",body)
    if n!=52:
        raise ValueError("Unexpected register-cache memory operation count")
    helpers=r'''
/* Only the locked image loop. Slow MMIO/bus-fault and real PPC-poll edges
 * materialize original state before dispatching and reload any mutations.
 * Plain guest RAM still has identical access ordering and byte width. */
#define NXBC_LOAD() do { NXBC_LOAD_BODY } while(0)
#define NXBC_STORE() do { NXBC_STORE_BODY } while(0)
#define NXBC_OFF(a) (((a)&0x7FFFFFFFu)&~(((a)>>1)&0x40000000u))
#define NXBC_ld16(e) ({ const u32 ea=(e),off=NXBC_OFF(ea);u16 v; \
    if(IS_MMIO(ea)||off>MEM_SIZE-2u){NXBC_STORE();v=ld16(ea);NXBC_LOAD();} \
    else {memcpy(&v,g_mem+off,2);v=ppc_bswap16(v);}v; })
#define NXBC_ld32(e) ({ const u32 ea=(e),off=NXBC_OFF(ea);u32 v; \
    if(IS_MMIO(ea)||off>MEM_SIZE-4u){NXBC_STORE();v=ld32(ea);NXBC_LOAD();} \
    else {memcpy(&v,g_mem+off,4);v=ppc_bswap32(v);}v; })
#define NXBC_st32(e,data) do { const u32 ea=(e),off=NXBC_OFF(ea),q=(data); \
    if(IS_MMIO(ea)||off>MEM_SIZE-4u){NXBC_STORE();st32(ea,q);NXBC_LOAD();} \
    else {const u32 v=ppc_bswap32(q);memcpy(g_mem+off,&v,4);} \
} while(0)
'''
    helpers=helpers.replace("NXBC_LOAD_BODY",loads).replace("NXBC_STORE_BODY",stores)
    decl="    u32 ct,"+",".join(f"r{x}" for x in registers)+";\n"
    end=r'''
        if(--ct==0u)break;
        if(--g_poll_countdown==0u){NXBC_STORE();ppc_poll(c);NXBC_LOAD();}
    }
    NXBC_STORE();
#undef NXBC_LOAD
#undef NXBC_STORE
#undef NXBC_OFF
#undef NXBC_ld16
#undef NXBC_ld32
#undef NXBC_st32
}
'''
    cached=helpers+"{\n"+decl+"    NXBC_LOAD();\n    for(;;){"+body+end
    return old,inline,cached
