#include "ppc.h"

u8 ld8(u32 ea) { return IS_MMIO(ea) ? mmio_read8(ea) : *ppc_ram_span(ea, 1, 0); }
u16 ld16(u32 ea) {
    if (IS_MMIO(ea)) return mmio_read16(ea);
    u16 v;
    memcpy(&v, ppc_ram_span(ea, sizeof v, 0), sizeof v);
    return ppc_bswap16(v);
}
u32 ld32(u32 ea) {
    if (IS_MMIO(ea)) return mmio_read32(ea);
    u32 v;
    memcpy(&v, ppc_ram_span(ea, sizeof v, 0), sizeof v);
    return ppc_bswap32(v);
}
u64 ld64(u32 ea) {
    if (IS_MMIO(ea)) return nx_mmio_read64(ea);
    u64 v;
    memcpy(&v, ppc_ram_span(ea, sizeof v, 0), sizeof v);
    return ppc_bswap64(v);
}
void st8(u32 ea, u8 v) {
    if (IS_MMIO(ea)) mmio_write8(ea, v);
    else *ppc_ram_span(ea, 1, 1) = v;
}
void st16(u32 ea, u16 v) {
    if (IS_MMIO(ea)) { mmio_write16(ea, v); return; }
    v = ppc_bswap16(v);
    memcpy(ppc_ram_span(ea, sizeof v, 1), &v, sizeof v);
}
void st32(u32 ea, u32 v) {
    if (IS_MMIO(ea)) { mmio_write32(ea, v); return; }
    v = ppc_bswap32(v);
    memcpy(ppc_ram_span(ea, sizeof v, 1), &v, sizeof v);
}
void st64(u32 ea, u64 v) {
    if (IS_MMIO(ea)) { nx_mmio_write64(ea, v); return; }
    v = ppc_bswap64(v);
    memcpy(ppc_ram_span(ea, sizeof v, 1), &v, sizeof v);
}
