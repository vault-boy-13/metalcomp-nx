"""Materialize narrowly adapted and locally pinned Route D sources in the NX build slot."""
from __future__ import annotations

from pathlib import Path
import re

from gc_input.identify import ROOT, atomic_bytes
from host_sources import validate_entry, verify_blob

SOURCE = ROOT / "src/nx"


def locked_sources(lock: dict, names) -> dict[str, Path]:
    rows = {r["path"]: r for r in lock["files"]}
    paths = {}
    for name in names:
        row = rows[name]
        path = validate_entry(row)
        verify_blob(row, path.read_bytes())
        paths[name] = path
    return paths


def replace(text: str, old: str, new: str) -> str:
    if text.count(old) != 1:
        raise ValueError(f"NX patch anchor changed: {old[:90]}")
    return text.replace(old, new, 1)


def bounded(text: str, start: str, end: str, new: str) -> str:
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[:a] + new + text[b:]


def update(path: Path, value: str | bytes) -> None:
    data = value.encode("utf-8") if isinstance(value, str) else value
    if not path.is_file() or path.read_bytes() != data:
        atomic_bytes(path, data)


def make_header(raw: str) -> str:
    raw = bounded(raw, "#ifdef _MSC_VER", "typedef uint8_t u8;",
                  "#define PPC_INLINE static inline __attribute__((always_inline))\n\n")
    raw = bounded(raw, "#define MEM_SIZE", "/* ---- conversões",
                  '#include "ppc_layout.inc"\n#include "ppc_memory.inc"\n\n')
    raw = bounded(raw, "PPC_INLINE u32 rotl32", "/* soma com carry", r"""
PPC_INLINE u32 rotl32(u32 v, u32 n) { n &= 31u; return (v << n) | (v >> ((0u - n) & 31u)); }
PPC_INLINE u32 cntlzw(u32 v) { return v ? (u32)__builtin_clz(v) : 32u; }

""")
    return "/* Local NX adaptation of locked GPLv3 Route D runtime/ppc.h. */\n" + raw


def make_host(raw: str) -> str:
    raw = replace(raw, '#include "ppc_funcs.h"', '#include "ppc_funcs.h"\n#include "nx_host.h"')
    # ISO section loading lives in the separate checked NX boot path.
    raw = bounded(raw, "void ppc_mem_init", "/* Tabela direta", r"""
void ppc_mem_init(void) {
    if (!g_mem) g_mem = (u8 *)calloc(1, MEM_SIZE);
    if (!g_mem) nx_fail(NULL, 0, "could not allocate 24 MiB MEM1");
}

""")
    raw = replace(raw, "for (u32 i = 0; i < g_ppc_func_count; i++) {",
                  'if (!g_fast) nx_fail(NULL, 0, "could not allocate dispatch cache");\n'
                  "        for (u32 i = 0; i < g_ppc_func_count; i++) {")
    raw = replace(raw, "if (off < FAST_WORDS * 4 && !(off & 3))",
                  "if (addr & 3u) return NULL;\n    if (off < FAST_WORDS * 4)")
    raw = replace(raw, "if (target < 0x01800000u)", "if (target < MEM_SIZE)")
    raw = bounded(raw, "    if (!fn) {", "void ppc_syscall", r"""
    if (!fn) nx_fail(c, target, "unresolved indirect target %08X", target);
    nx_checkpoint(c, target, "indirect dispatch");
#ifdef __SWITCH__
    /* Bounded provenance for the observed original asset-init loading path.
     * Record actual virtual-call input/output, never affect guest decisions. */
    extern void nx_load_object_trace(PPCContext *, u32, u32, int);
    const int observed = target == 0x801162E8u && c->lr == 0x8010D0B0u;
    const u32 object = c->r[3];
    extern int nx_lp_active;
    extern u64 nx_monotonic_ticks(void);
    extern void nx_lp_end(unsigned kind,u64 start);
    const int lp_bink = target == 0x803790D8u && c->lr == 0x8036DB78u;
    extern int nx_lp_bink_enter(PPCContext *);
    extern void nx_lp_bink_leave(int);
    const int lp_scope = nx_lp_active && lp_bink ? nx_lp_bink_enter(c) : -1;
    if (observed) nx_load_object_trace(c, target, object, 0);
    const u64 lp = nx_lp_active && (observed || lp_bink) ? nx_monotonic_ticks() : 0;
#endif
    fn(c);
#ifdef __SWITCH__
    if (lp) nx_lp_end(lp_bink ? 5u : 4u,lp);
    if (observed) nx_load_object_trace(c, target, object, 1);
    if (lp_scope>=0) nx_lp_bink_leave(lp_scope);
#endif
}

void ppc_unimplemented(PPCContext *c, u32 pc, u32 inst) {
    nx_fail(c, pc, "unsupported Gekko instruction %08X at %08X", inst, pc);
}

""")
    raw = bounded(raw, "    fprintf(stderr", "/* O runtime", r"""
    nx_fail(c, pc, "Gekko trap at %08X", pc);
}

""")
    return "/* Local NX adaptation of locked GPLv3 Route D runtime/host.c. */\n" + raw


def prepare_abi(work: Path, sources: dict[str, Path]) -> tuple[Path, Path]:
    runtime = work / "runtime"
    header, host = runtime / "ppc.h", runtime / "host.c"
    update(header, make_header(sources["d/runtime/ppc.h"].read_text(encoding="utf-8")))
    update(host, make_host(sources["d/runtime/host.c"].read_text(encoding="utf-8")))
    return header, host


def hle_map(generated: Path) -> dict[str, int]:
    expression = (
        r"void f_([0-9A-F]{8})_orig\(PPCContext \*c\);\n"
        r"void (hle_[A-Za-z0-9_]+)\(PPCContext \*c\);"
    )
    pairs = re.findall(expression, (generated / "ppc_funcs.h").read_text(encoding="utf-8"))
    hles = {name: int(ea, 16) for ea, name in pairs}
    if len(pairs) != 62 or len(hles) != 62 or len(set(hles.values())) != 62:
        raise ValueError("Unexpected Route D HLE wrapper inventory")
    return hles
