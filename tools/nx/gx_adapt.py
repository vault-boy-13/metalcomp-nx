"""Materialize and adapt the pinned Route D GX FIFO/texture decoding code.
No original CPU interpreter or Windows renderer is imported. Commands are parsed
on the one runtime owner, preserving partial packets and explicit PE completion.
"""
from pathlib import Path
from nx.adapt import replace, bounded, update

GX_FILES=("d/runtime/gx/gx_internal.h","d/runtime/gx/gx_fifo.c","d/runtime/gx/gx_tex.c")

def prepare_gx(work, pinned):
    out=work/"runtime/gx"
    hdr=pinned[GX_FILES[0]].read_text(encoding="utf-8")
    hdr=hdr.replace('#include "../rt.h"','#include "nx.h"')
    hdr=hdr.replace("void gxb_pump_messages(void);","void gxb_pump_messages(void);\nvoid gxb_sync(void);\nvoid gxb_retrace_sync(void);\nvoid gxb_cleanup(void);\nvoid nx_gx_cleanup(void);")
    update(out/"gx_internal.h",hdr)
    tex=pinned[GX_FILES[2]].read_text(encoding="utf-8")
    update(out/"gx_tex.c",tex)
    src=pinned[GX_FILES[1]].read_text(encoding="utf-8")
    src=bounded(src,"#define WIN32_LEAN_AND_MEAN","GXRegs g_gx;", '#include "gx_internal.h"\n\n')
    src=src.replace("static __forceinline","static inline __attribute__((always_inline))").replace("_byteswap_ushort","ppc_bswap16")
    src=replace(src,"    return host_ptr(g_gx.array_base[array] + idx * g_gx.array_stride[array]);",r"""
    const u64 address=(u64)g_gx.array_base[array]+(u64)idx*g_gx.array_stride[array];
    if(address>=MEM_SIZE) nx_fail(NULL,0,"GX indexed vertex address %llX",(unsigned long long)address);
    return ppc_ram_span((u32)address,direct_size ? direct_size : 1,0);""")
    src=replace(src,"    g_idx = (u32 *)realloc(g_idx, sizeof(u32) * g_vcap * 3);",
                '    g_idx = (u32 *)realloc(g_idx, sizeof(u32) * g_vcap * 3);\n'
                '    if (!g_vin || !g_idx) nx_fail(NULL,0,"GX vertex allocation failed");')
    src=replace(src,"    if (addr >= 0x1000 + 0x60) return;",
                '    if (addr >= 0x1000 + 0x60) nx_fail(NULL,0,"GX XF address %X",addr);')
    src=replace(src,"    if (dst + len > sizeof g_tmem) len = sizeof g_tmem - dst;\n    memcpy(g_tmem + dst, host_ptr(src), len);",
                '    if (dst > sizeof g_tmem || len > sizeof g_tmem - dst) nx_fail(NULL,0,"GX TLUT span");\n'
                '    if (len) memcpy(g_tmem + dst, ppc_ram_span(src,len,0), len);')
    src=replace(src,"const u8 *src = host_ptr(g_gx.array_base[arr] + idx * g_gx.array_stride[arr]);",
                '''const u64 ea=(u64)g_gx.array_base[arr]+(u64)idx*g_gx.array_stride[arr];
        if(ea>=MEM_SIZE) nx_fail(NULL,0,"GX XF indexed span");
        const u8 *src = ppc_ram_span((u32)ea,n*4u,0);''')
    src=replace(src,"        if (!in_dl && size < 0x01000000) {\n            u32 used, dummy;\n            run_commands(host_ptr(addr), size, &used, &dummy, 1);\n        }",
                '''        if (in_dl >= 8 || size >= 0x01000000) nx_fail(NULL,0,"GX display-list extent/nesting");
        if (size) {
            u32 used, dummy;
            run_commands(ppc_ram_span(addr,size,0), size, &used, &dummy, in_dl+1);
            if(used!=size) nx_fail(NULL,0,"truncated GX DL %08X %u/%u",addr,used,size);
        }''')
    src=replace(src,"        if (g_stats.unknown < 20) LOG(\"GX: opcode desconhecido %02X\", op);\n        return 1;",
                '        nx_fail(NULL,0,"GX unsupported FIFO opcode %02X",op);')
    src=replace(src,"            u32 total = 3 + count * (u32)vtx_format(op & 7)->size;",
                '''            int stride=vtx_format(op&7)->size;
            if(stride<=0 || stride>512) nx_fail(NULL,0,"GX vertex stride %d vat=%u",stride,op&7);
            u32 total = 3 + count * (u32)stride;''')
    marker = "static u32 run_one(const u8 *p, u32 avail, u32 *need, int in_dl) {"
    src = replace(src, marker, r"""
/* The SDK's __GXSendFlushPrim emits a direct VAT0 triangle strip
 * whose vertex payload is entirely zero. All decoded positions and
 * position-matrix indices are equal, so it has no rasterized area
 * (even if array element zero or old transform state contains NaN).
 * Consume exactly the packet and preserve ordering without asking the
 * backend to transform a dummy draw. Never treat a DL as a flush. */
static bool zero_flush_strip(const u8 *data,u32 count,int stride) {
    if(count<3 || count>64 || !((g_gx.vcd_lo>>9)&3u))return false;
    for(u32 i=0;i<count*(u32)stride;i++)if(data[i])return false;
    return true;
}
static u64 zero_flush_strips;

""" + marker)
    src = replace(src, "            draw_prim((op >> 3) & 7, op & 7, count, p + 3);", r"""
            if (!in_dl && op==0x98u && zero_flush_strip(p+3,count,stride)) {
                /* GXSendFlushPrim only writes FIFO bytes; it does not wait for
                 * a finish/token. The next real draw snapshots BP/XF and uses
                 * the same ordered deko3d queue. Keep PE/DRAW_DONE, XFB/EFB
                 * readback, explicit sync and fenced slot retirement intact. */
                if(++zero_flush_strips<=8 || !(zero_flush_strips%1024u))
                    nx_log("GX zero-strip FIFO marker #%llu VAT0 count=%u stride=%d; no redundant CPU fence",
                           (unsigned long long)zero_flush_strips,count,stride);
            } else draw_prim((op >> 3) & 7, op & 7, count, p + 3);
""".lstrip("\n").rstrip())
    a=src.index("/* ---- entrada pelo write-gather pipe")
    src=src[:a]+r"""
static u8 *pending;
static u32 pending_used, pending_cap, pending_need=1;
static bool initialized;

static void post_pe(u8 kind, u16 token) {
    gxb_sync();
    if (kind==0) mmio_pe_finish();
    else mmio_pe_token(token,kind==2);
}

void gx_init(void) {
    if(initialized) return;
    memset(&g_gx,0,sizeof g_gx);
    g_gx.bp_mask=0xFFFFFFu;
    initialized=true;
    nx_log("GX FIFO: pinned D decoder, synchronous ordered packets");
}
void gx_fifo_bytes(const u8 *b,int n,int linked) {
    if(!linked || n<=0) return;
    gx_init();
    if(pending_used+(u32)n>0x02000000u) nx_fail(NULL,0,"GX FIFO packet exceeds bounded buffer");
    if (pending_used+(u32)n>pending_cap) {
        u32 cap=pending_cap?pending_cap*2u:256u;
        while(cap<pending_used+(u32)n) cap*=2u;
        u8 *ptr=realloc(pending,cap);
        if(!ptr) nx_fail(NULL,0,"GX FIFO allocation");
        pending=ptr; pending_cap=cap;
    }
    memcpy(pending+pending_used,b,n);
    pending_used+=(u32)n;
    while(pending_used>=pending_need) {
        u32 need=0, used=run_one(pending,pending_used,&need,0);
        if(!used) {
            if(need<=pending_used || need>0x02000000u) nx_fail(NULL,0,"GX invalid FIFO packet length %u",need);
            pending_need=need; break;
        }
        ++g_stats.cmds;
        pending_used-=used;
        if(pending_used) memmove(pending,pending+used,pending_used);
        pending_need=1;
    }
}
void gx_fifo_put(u32 v,int size) {
    if(size!=1 && size!=2 && size!=4) nx_fail(NULL,0,"GX gather width %d",size);
    u8 b[4]={(u8)(v>>24),(u8)(v>>16),(u8)(v>>8),(u8)v};
    gx_fifo_bytes(b+4-size,size,1);
}
void gx_sync(void) { gxb_sync(); }
void gx_fifo_flush(void) { gx_sync(); }
void gx_kick(void) {}
void gx_poll_async(void) {}
void gx_retrace(void) { gxb_retrace_sync(); }
void gx_idle_wait(u32 ms) { nx_idle_wait(ms); }
void gx_frame_pump(void) {}
void gx_print_stats(void) {
    nx_log("GX cmds=%llu draws=%llu verts=%llu DL=%llu pending=%u zero_strips=%llu",
           (unsigned long long)g_stats.cmds,(unsigned long long)g_stats.draws,
           (unsigned long long)g_stats.verts,(unsigned long long)g_stats.dl_calls,pending_used,(unsigned long long)zero_flush_strips);
}
void nx_gx_cleanup(void) {
    if(initialized) gx_print_stats();
    gxb_cleanup();
    free(pending); free(g_vin); free(g_idx);
}
"""
    update(out/"gx_fifo.c","/* Local GPLv3 adaptation of locked Route D runtime/gx/gx_fifo.c. */\n"+src)
    return [out/"gx_fifo.c",out/"gx_tex.c"]
