/* Optional local Bink image-loop helpers. Same checked big-endian bus and
 * byte order as memory.c; only the proven sample/store loop would inline
 * MEM1. Non-RAM and MMIO keep the original dispatcher and transaction. */
#ifndef METALCOMP_BINK_CONVERT_H
#define METALCOMP_BINK_CONVERT_H
static inline u16 nx_bink_ld16(u32 ea) {
    if (IS_MMIO(ea)) return ld16(ea);
    u16 v;
    memcpy(&v,ppc_ram_span(ea,sizeof v,0),sizeof v);
    return ppc_bswap16(v);
}
static inline u32 nx_bink_ld32(u32 ea) {
    if (IS_MMIO(ea)) return ld32(ea);
    u32 v;
    memcpy(&v,ppc_ram_span(ea,sizeof v,0),sizeof v);
    return ppc_bswap32(v);
}
static inline void nx_bink_st32(u32 ea,u32 v) {
    if (IS_MMIO(ea)) { st32(ea,v); return; }
    v=ppc_bswap32(v);
    memcpy(ppc_ram_span(ea,sizeof v,1),&v,sizeof v);
}
#endif
