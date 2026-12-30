/* NX replacement for the pinned D memory bus. Little-endian host, BE guest. */
#define MEM_SIZE 0x01800000u
#define MEM_MASK 0x01FFFFFFu

extern u8 *g_mem;

_Noreturn void nx_bus_fault(u32 ea, u32 width, int write, const void *at);
u32 mmio_read32(u32 ea);
u16 mmio_read16(u32 ea);
u8 mmio_read8(u32 ea);
void mmio_write32(u32 ea, u32 v);
void mmio_write16(u32 ea, u16 v);
void mmio_write8(u32 ea, u8 v);
u64 nx_mmio_read64(u32 ea);
void nx_mmio_write64(u32 ea, u64 value);

#define IS_MMIO(ea) ((((ea) >> 24) | 4u) == 0xCCu)

PPC_INLINE u8 *ppc_ram_span(u32 ea, u32 size, int write) {
    u32 off = (ea & 0x7FFFFFFFu) & ~((ea >> 1) & 0x40000000u);
    /* Physical, 0x80000000 cached, or 0xC0000000 uncached; no 0x40000000 alias. */
    if (__builtin_expect(size > MEM_SIZE || off >= MEM_SIZE || off > MEM_SIZE - size, 0))
        nx_bus_fault(ea, size, write, __builtin_return_address(0));
    return g_mem + off;
}
PPC_INLINE u8 *host_ptr(u32 ea) { return ppc_ram_span(ea, 1, 0); }

PPC_INLINE u16 ppc_bswap16(u16 v) { return __builtin_bswap16(v); }
PPC_INLINE u32 ppc_bswap32(u32 v) { return __builtin_bswap32(v); }
PPC_INLINE u64 ppc_bswap64(u64 v) { return __builtin_bswap64(v); }
/* One locked generated TU calls this MSVC spelling directly. Never use LP64 long. */
PPC_INLINE u32 _byteswap_ulong(u32 v) { return ppc_bswap32(v); }

/* Out-of-line checked bus for the first diagnostic package, not the FPS profile. */
u8 ld8(u32 ea);
u16 ld16(u32 ea);
u32 ld32(u32 ea);
u64 ld64(u32 ea);
void st8(u32 ea, u8 v);
void st16(u32 ea, u16 v);
void st32(u32 ea, u32 v);
void st64(u32 ea, u64 v);
