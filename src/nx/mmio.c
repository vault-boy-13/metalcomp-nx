/* Bootstrap subset of the Route D device boundary, no simulated successful GX/audio. */
#include <inttypes.h>
#include "nx.h"
#include "dsp/dsp.h"
#include "gx/gx_internal.h"

typedef enum { NONREG, CP, PE, VI, PI, MI, DSP, DI, SI, EXI, AI, FIFO, EFB } Device;

static u8 io[0x10000];
static u8 *aram;
static u64 retrace_base;
static unsigned exi_transfers, si_transfers;
static u8 sram[64];
static int sram_mode; /* 0 command, 1 read, 2 write */
static unsigned sram_cursor;
static u64 ai_last_tb, ai_fraction;
static u32 ai_samples;
u64 g_fifo_bytes;
u32 g_retrace_count;
#define ARAM_BYTES 0x01000000u
#define DSPCR 0x500Au
#define DSP_HALT 0x0004u
#define DSP_ACK 0x00A8u

static u32 rd(u32 off, unsigned n) {
    u32 value = 0;
    for (unsigned i = 0; i < n; ++i) value = (value << 8) | io[off + i];
    return value;
}
static void wr(u32 off, unsigned n, u32 v) {
    for (unsigned i = n; i != 0; --i) { io[off + i - 1] = (u8)v; v >>= 8; }
}

static Device device(u32 ea, unsigned n) {
    if ((n != 1 && n != 2 && n != 4) || (ea & (n - 1))) return NONREG;
    if ((ea >> 24) == 0xC8u) return EFB;
    if ((ea & 0xFFFFF000u) == 0xCC008000u) return FIFO;
    if (ea < 0xCC000000u || ea > 0xCC010000u - n) return NONREG;
    u32 o = ea - 0xCC000000u;
    if (o + n <= 0x0040u && n != 1) return CP;
    if (o >= 0x1000u && o + n <= 0x1020u && n != 1) return PE;
    if (o >= 0x2000u && o + n <= 0x2078u && n != 1) return VI;
    if (o >= 0x3000u && o + n <= 0x3028u && n == 4) return PI;
    if (o >= 0x4000u && o + n <= 0x4024u && n != 1) return MI;
    if (o >= 0x5000u && o + n <= 0x503Cu && n != 1) return DSP;
    if (o >= 0x6000u && o + n <= 0x6028u && n == 4) return DI;
    if (o >= 0x6400u && ((o + n <= 0x6440u) || (o >= 0x6480u && o + n <= 0x6500u)) && n == 4)
        return SI;
    if (o >= 0x6800u && o + n <= 0x683Cu && n == 4) return EXI;
    if (o >= 0x6C00u && o + n <= 0x6C10u && n == 4) return AI;
    return NONREG;
}

/* CPU write-gather FIFO ring: same D ownership and physical addresses. */
static bool fifo_linked=true;
static u32 fifo_pending;
static void wgp_sync(void) {
    if(!fifo_pending) return;
    const u32 base=rd(0x300C,4)&0x03FFFFE0u,end=rd(0x3010,4)&0x03FFFFE0u;
    if(base && end>base){
        u32 wp=rd(0x3014,4)&0x03FFFFFFu;
        const u32 size=end-base;
        if(wp<base || wp>=end) wp=base;
        wp=base+(wp-base+fifo_pending%size)%size;
        wr(0x3014,4,wp);
    }
    fifo_pending=0;
}
static void wgp_update(void){
    wgp_sync();
    const u32 base=rd(0x300C,4)&0x03FFFFE0u;
    const u32 gp=((rd(0x0022,2)<<16)|rd(0x0020,2))&0x03FFFFE0u;
    fifo_linked=!base||base==gp;
}
static bool wgp_reg(u32 o){return (o>=0x300Cu&&o<0x3018u)||o==0x0020u||o==0x0022u;}
static void fifo_write(u32 v,unsigned n){
    g_fifo_bytes+=n;
    if(fifo_linked){fifo_pending+=n; gx_fifo_put(v,n);return;}
    const u32 base=rd(0x300C,4)&0x03FFFFE0u,end=rd(0x3010,4)&0x03FFFFE0u;
    u32 wp=rd(0x3014,4)&0x03FFFFFFu;
    if(!base||end<=base||wp<base||wp>=end||end>MEM_SIZE)
        nx_fail(NULL,0,"GX display-list FIFO invalid base=%X end=%X wp=%X",base,end,wp);
    for(unsigned i=0;i<n;i++){
        st8(wp,(u8)(v>>(8u*(n-i-1u))));
        if(++wp>=end) wp=base;
    }
    wr(0x3014,4,wp);
}
void mmio_pe_finish(void){
    u16 v=(u16)(rd(0x100A,2)|8u);
    wr(0x100A,2,v);
    if(v&2u) irq_raise(19);
}
void mmio_pe_token(u16 token,int irq){
    wr(0x100E,2,token);
    if(irq){u16 v=(u16)(rd(0x100A,2)|4u); wr(0x100A,2,v); if(v&1u) irq_raise(18);}
}

static _Noreturn void at_device(u32 ea, unsigned n, int write, u32 v,
                                const char *why, const void *at) {
    if (write) nx_fail(NULL, 0, "%s: write%u EA=%08X value=%08X native+%08" PRIXPTR,
                       why, n * 8, ea, v, nx_native_offset(at));
    nx_fail(NULL, 0, "%s: read%u EA=%08X native+%08" PRIXPTR,
            why, n * 8, ea, nx_native_offset(at));
}

void mmio_dsp_poll(void) {
    nx_dsp_pump();
    if (dsp_take_cpu_interrupt()) {
        const u16 cr=(u16)(rd(DSPCR,2)|0x80u);
        wr(DSPCR,2,cr);
        if(cr & 0x100u) irq_raise(7);
    }
}

static u16 read16(Device d, u32 o) {
    u16 v = (u16)rd(o, 2);
    if (d == CP && o == 0) return (u16)(v | 0x000Cu); /* empty CP, no FIFO data accepted */
    if (d == VI && o == 0x202Cu) {
        const u64 frac = tb_now() % (TB_HZ * 1001u);
        return (u16)((frac * 31500000u / (TB_HZ * 1001u)) % 525u + 1u);
    }
    if(d==DSP) {
        if(o==0x5000u) return dsp_cpu_read_mail_hi(1);
        if(o==0x5004u) return dsp_cpu_read_mail_hi(0);
        if(o==0x5006u) return dsp_cpu_read_mail_lo(0);
        if(o==DSPCR) { mmio_dsp_poll(); return (u16)((rd(DSPCR,2)&~0x0C07u)|dsp_cpu_read_control()); }
    }
    return v;
}

/* AI streaming sample counter is a clocked hardware register, distinct from
 * PCM DMA.  Starting its counter must not fabricate or require a PCM buffer. */
static void ai_sync(void) {
    const u64 now=tb_now();
    const u64 elapsed=now-ai_last_tb;
    ai_last_tb=now;
    const u32 cr=rd(0x6C00,4);
    if(!(cr&1u)) return;
    const u32 hz=(cr&2u)?48000u:32000u;
    const u64 ticks=(elapsed%TB_HZ)*hz+ai_fraction;
    const u64 delta=(elapsed/TB_HZ)*hz+ticks/TB_HZ;
    ai_fraction=(u64)(ticks%TB_HZ);
    const u32 previous=ai_samples;
    ai_samples+=(u32)delta;
    const u32 distance=rd(0x6C0C,4)-previous;
    if((cr&0x10u) && !(cr&8u) && delta && distance && distance<=delta) {
        wr(0x6C00,4,cr|8u);
        if(cr&4u) irq_raise(8);
    }
}

static void ai_control(u32 value) {
    ai_sync();
    const u32 old=rd(0x6C00,4);
    if(value&0x20u) { ai_samples=0; ai_fraction=0; }
    if((old^value)&2u) ai_fraction=0;
    wr(0x6C00,4,(value&~0x28u)|(old&8u&~value));
}

static u32 mmio_read(u32 ea, unsigned n, const void *at) {
    Device d = device(ea, n);
    if (d == NONREG) at_device(ea, n, 0, 0, "unsupported MMIO aperture/alignment/width", at);
    if (d == EFB || d == FIFO) at_device(ea, n, 0, 0, "GX read backend not implemented", at);
    nx_mmio_read_trace(ea, n, at);
    const u32 o = ea & 0xFFFFu;
    if (o==0x3014u) wgp_sync();
    if (d==CP || d==PE) gx_sync();
    if (d == CP || d == PE || d == VI || d == MI || d == DSP) {
        if (n == 2) return read16(d, o);
        const u32 high = read16(d, o);
        const u32 low = read16(d, o + 2);
        return (high << 16) | low;
    }
    if(d==AI){ai_sync(); if(o==0x6C08u) return ai_samples;}
    return rd(o, n);
}

/* Pinned-D reference compatibility for the two observed Bink ARQ
 * signed-underflow requests. Windows logs their rejection and completes
 * the ARAM interrupt without copying a byte. Not a hardware DMA model. */
static bool aram_reference_underflow(PPCContext *c,u32 cnt,u32 mm,u32 ar) {
    if(!c || (cnt!=0xFFFFFA20u && cnt!=0xFFFFFA00u) ||
       c->lr!=0x80322DC4u || c->r[29]!=0 || c->r[31]!=cnt ||
       (c->r[28]&0x03FFFFE0u)!=mm || (c->r[30]&(ARAM_BYTES-32u))!=ar)
        return false;
    const u32 sp=c->r[1];
    if(sp<0x80000000u || sp>0x80000000u+MEM_SIZE-0x30u || (sp&3u))return false;
    const u32 caller=ld32(sp+0x2Cu); /* ARStartDMA frame's original ARQ caller */
    return caller==0x80324950u || caller==0x80324B08u;
}

static void aram_transfer(PPCContext *c, u32 cnt) {
    const u32 mm = rd(0x5020, 4) & 0x03FFFFE0u;
    const u32 ar = rd(0x5024, 4) & (ARAM_BYTES - 32u);
    const u32 len = cnt & 0x7FFFFFE0u;
    const bool to_mem1 = !!(cnt & 0x80000000u);
    if (len > ARAM_BYTES - ar || mm >= MEM_SIZE || len > MEM_SIZE - mm) {
        if(!aram_reference_underflow(c,cnt,mm,ar))
            nx_fail(c, 0, "out-of-range ARAM DMA MEM1=%08X ARAM=%08X length=%08X", mm, ar, len);
        static unsigned rejected;
        if(++rejected<=8 || !(rejected%128u))
            nx_log("ARAM reference reject #%u: MEM1=%08X ARAM=%08X raw=%08X no copy, complete ARQ",rejected,mm,ar,cnt);
    } else {
        if (!aram) aram = (u8 *)calloc(1, ARAM_BYTES);
        if (!aram) nx_fail(c, 0, "could not allocate 16 MiB ARAM");
        u8 *ram = ppc_ram_span(mm, len, to_mem1);
        if (to_mem1) memcpy(ram, aram + ar, len);
        else{
            memcpy(aram + ar, ram, len);
#ifndef METALCOMP_HOST_TEST
            if(nx_movie_pcm_active())nx_movie_pcm_aram(mm,ar,ram,len);
#endif
        }
    }
    wr(0x5028, 4, cnt & 0x80000000u);
    const u16 cr = (u16)(rd(DSPCR, 2) | 0x20u);
    wr(DSPCR, 2, cr);
    if (cr & 0x40u) irq_raise(6);
}

static void validate_write(Device d, u32 ea, unsigned n, u32 v, const void *at) {
    const u32 o = ea & 0xFFFFu;
    if (d == NONREG) at_device(ea, n, 1, v, "unsupported MMIO aperture/alignment/width", at);
    if (d == EFB) at_device(ea, n, 1, v, "GX FIFO/EFB backend not implemented", at);
    if (d == DI && o == 0x601Cu && (v & 1u))
        at_device(ea, n, 1, v, "raw DI command requires drive adapter (SDK DVD HLE only)", at);
    if (d == SI && o == 0x6434u && (v & 1u)) {
        const unsigned out_len = (v >> 16) & 0x7Fu, in_len = (v >> 8) & 0x7Fu;
        if (io[0x6480] != 0 || out_len != 1 || in_len != 3)
            at_device(ea, n, 1, v, "unimplemented raw SI command (only GET_TYPE supported)", at);
    }
    if (d == EXI && (o - 0x6800u) % 0x14u == 0xCu && (v & 1u)) {
        const u32 base = o - 0xCu;
        const u32 cs = rd(base, 4) & 0x380u;
        if ((cs && (cs & (cs - 1u))) || (v & 0xCu) == 0xCu)
            at_device(ea, n, 1, v, "EXI selection/transfer mode unsupported", at);
        if (base == 0x6800u && cs == 0x100u) {
            const unsigned mode = (v >> 2) & 3u;
            const unsigned len = (v & 2u) ? rd(base + 8, 4) : (((v >> 4) & 3u) + 1u);
            const u32 command = rd(base + 0x10u, 4);
            if (!sram_mode) {
                if ((v & 2u) || len != 4 || mode != 1 ||
                        !(((command & 0x80000000u) == 0) ? command == 0x20000100u :
                        (command >= 0xA0000100u &&
                         !(command & 63u) && ((command - 0xA0000100u) >> 6) < sizeof sram)))
                    at_device(ea, n, 1, v, "unimplemented built-in EXI command", at);
            } else {
                if (sram_cursor > sizeof sram || len > sizeof sram - sram_cursor ||
                        (sram_mode == 1 && mode != 0) || (sram_mode == 2 && mode != 1))
                    at_device(ea, n, 1, v, "invalid EXI SRAM transfer span/direction", at);
                if (v & 2u) {
                    const u32 addr = rd(base + 4, 4);
                    if ((addr | len) & 31u) at_device(ea, n, 1, v, "unaligned EXI SRAM DMA", at);
                    (void)ppc_ram_span(addr, len, mode == 0);
                }
            }
        } else if (v & 2u) {
            at_device(ea, n, 1, v, "EXI DMA requires selected SRAM peripheral", at);
        }
    }
    if (d == MI && o < 0x4010u && v)
        at_device(ea, n, 1, v, "MI protection range requires bus support", at);
}

/* AI DMA cadence and IRQ contract derived from locked D runtime/mmio.c.
 * Contents are real guest samples, never a fabricated completion. */
static u64 dma_gen,dma_active,dma_due;
bool nx_mmio_live_ai_fixture_ready(void){
    return dma_active&&(rd(0x5036,2)&0xffffu)==0x8014u;
}
static void ai_dma_event(PPCContext *c,u64 gen){
    (void)c;
    if(!dma_active||gen!=dma_active)return;
    u32 blocks=rd(0x5036,2)&0x7FFFu;
    u32 addr=rd(0x5030,4)&0x03FFFFE0u;
    if(blocks){
        const u64 lp=nx_lp_ev_begin();
        nx_audio_push(addr,blocks*32u);
        if(lp)nx_lp_end(NXLP_EV_AUDIO,lp);
    }
    u16 cr=(u16)(rd(DSPCR,2)|8u);
    wr(DSPCR,2,cr);if(cr&0x10u)irq_raise(5);
    u64 dt=blocks?TB_HZ*blocks*8u/32000u:TB_HZ/200u;
    dma_due+=dt;u64 now=tb_now();if(dma_due+TB_HZ/10u<now)dma_due=now+dt;
    ev_schedule(dma_due,ai_dma_event,gen);
}
static void ai_dma_control(u16 v){
    if(v&0x8000u){
        if(!dma_active){
            dma_active=++dma_gen;dma_due=tb_now();
            nx_log("AI DMA start EA=%08X blocks=%u",rd(0x5030,4)&0x03FFFFE0u,v&0x7FFFu);
            ev_schedule(dma_due,ai_dma_event,dma_active);
        }
    }else dma_active=0;
}
static void write16(Device d, u32 off, u16 v) {
    if (d == PE && off == 0x100Au) {
        v = (u16)((v & ~0xCu) | (rd(off, 2) & 0xCu & ~v));
    } else if (d == DSP && off == DSPCR) {
        const u16 cur=(u16)rd(off,2), dspbits=dsp_cpu_write_control(v);
        v=(u16)((v & ~0x0CAFu) | (cur & DSP_ACK & ~v) | dspbits);
    } else if (d == DSP && off == 0x5000u) {
        dsp_cpu_write_mail_hi(v); return;
    } else if (d == DSP && off == 0x5002u) {
        dsp_cpu_write_mail_lo(v); return;
    }
    wr(off, 2, v);
    if (d == DSP && off == 0x502Au) aram_transfer(nx_diagnostic_context(), rd(0x5028, 4));
    if (d == DSP && off == 0x5036u) ai_dma_control(v);
}

/* Controller completion follows the pinned D runtime/mmio.c:exi_cr_write
 * (GPLv3). Onboard SRAM is now a real 64-byte virtual storage endpoint.
 * Only measured commands are admitted; the other absent slots have no slave. */
static void exi_transfer(u32 o, u32 v) {
    const u32 base = o - 0xCu;
    const u32 channel = (base - 0x6800u) / 0x14u;
    const u32 select = (rd(base, 4) >> 7) & 7u;
    const u32 outgoing = rd(base + 0x10u, 4);
    wr(o, 4, v & ~1u);
    if (!(v & 1u)) return;
    const unsigned mode = (v >> 2) & 3u;
    const unsigned bytes = (v & 2u) ? rd(base + 8, 4) : (((v >> 4) & 3u) + 1u);
    if (channel == 0 && select == 2) {
        if (!sram_mode) {
            sram_mode = outgoing & 0x80000000u ? 2 : 1;
            sram_cursor = sram_mode == 1 ? 0u : (outgoing - 0xA0000100u) >> 6;
            nx_log("EXI SRAM command=%08X offset=%u %s",outgoing,sram_cursor,sram_mode==1?"read":"write");
        } else {
            if (v & 2u) {
                u8 *ptr = ppc_ram_span(rd(base + 4,4), bytes, sram_mode == 1);
                if (sram_mode == 1) memcpy(ptr, sram + sram_cursor, bytes);
                else memcpy(sram + sram_cursor, ptr, bytes);
                nx_log("EXI SRAM DMA %s %u bytes EA=%08X",sram_mode==1?"read":"write",bytes,rd(base+4,4));
            } else if (sram_mode == 1) {
                u32 in=0;
                for (unsigned j=0;j<bytes;j++) in |= (u32)sram[sram_cursor+j] << (24u-j*8u);
                wr(base + 0x10u,4,in);
            } else {
                for (unsigned j=0;j<bytes;j++) sram[sram_cursor+j] = (u8)(outgoing >> (24u-j*8u));
            }
            sram_cursor += bytes;
        }
    } else {
        if (mode != 1) wr(base + 0x10u, 4, 0);
        if (exi_transfers++ < 12)
            nx_log("EXI empty bus ch=%u cs=%u mode=%u bytes=%u tx=%08X TC", channel, select,
                   mode,bytes,outgoing);
    }
    const u32 csr = rd(base, 4) | 8u;
    wr(base, 4, csr);
    if (csr & 4u) irq_raise(10u + 3u * channel);
}

/* SI GET_TYPE: real short packet, link presence, transfer-complete and IRQ.
 * Port 0 is backed by the libnx HID pad; other ports are explicitly disconnected. */
static void si_command(u32 v) {
    const u32 old = rd(0x6434, 4);
    u32 csr = (v & ~(0xA0000001u)) | (old & 0x80000000u & ~v);
    if (v & 1u) {
        const unsigned port = (v >> 1) & 3u;
        const unsigned shift = 8u * (3u - port);
        u32 status = rd(0x6438, 4) & ~(0xFu << shift);
        bool connected = nx_controller_connected(port);
        if (connected) {
            io[0x6480] = 0x09; io[0x6481] = 0; io[0x6482] = 0;
        } else {
            memset(io + 0x6480, 0, 3);
            status |= 8u << shift; /* NO_RESPONSE */
            csr |= 0x20000000u;    /* COMERR */
        }
        wr(0x6438, 4, status);
        csr |= 0x80000000u;
        if (si_transfers++ < 12)
            nx_log("SI GET_TYPE port=%u connected=%u result=%06X", port, connected, connected ? 0x090000 : 0);
        if (csr & 0x40000000u) irq_raise(20);
    }
    wr(0x6434, 4, csr);
}

static void mmio_write(u32 ea, unsigned n, u32 v, const void *at) {
    const Device d = device(ea, n);
    validate_write(d, ea, n, v, at);
    nx_mmio_write_trace(ea, n, v, at);
    if(d==FIFO){fifo_write(v,n);return;}
    const u32 o = ea & 0xFFFFu;
    if(wgp_reg(o)){
        wgp_sync();wr(o,n,v);wgp_update();return;
    }
    if (d == CP || d == PE || d == VI || d == MI || d == DSP) {
        if (n == 2) { write16(d, o, (u16)v); return; }
        write16(d, o, (u16)(v >> 16));
        write16(d, o + 2, (u16)v);
    } else if (d == EXI && (o - 0x6800u) % 0x14u == 0xCu) {
        exi_transfer(o, v);
    } else if (d == EXI && (o - 0x6800u) % 0x14u == 0) {
        if (o == 0x6800u && (rd(o, 4) & 0x380u) != (v & 0x380u)) { sram_mode=0; sram_cursor=0; }
        wr(o, 4, (v & ~0x80Au) | ((rd(o,4) & 0x80Au) & ~v));
    } else if (d == SI && o == 0x6434u) {
        si_command(v);
    } else if (d == SI && o == 0x6438u) {
        wr(o, n, rd(o, n) & ~v);
    } else if(d==AI && o==0x6C00u){
        ai_control(v);
    } else if(d==AI && o==0x6C08u){
        ai_sync(); ai_samples=v; ai_fraction=0;
    } else if (d == PI && o == 0x3000u) {
        wr(o, n, (rd(o, n) & ~v) | 0x00010000u); /* W1C cause; physical reset button released */
    } else {
        wr(o, n, v);
    }
}

u8 mmio_read8(u32 ea) { return (u8)mmio_read(ea, 1, __builtin_return_address(0)); }
u16 mmio_read16(u32 ea) { return (u16)mmio_read(ea, 2, __builtin_return_address(0)); }
u32 mmio_read32(u32 ea) { return mmio_read(ea, 4, __builtin_return_address(0)); }
void mmio_write8(u32 ea, u8 v) { mmio_write(ea, 1, v, __builtin_return_address(0)); }
void mmio_write16(u32 ea, u16 v) { mmio_write(ea, 2, v, __builtin_return_address(0)); }
void mmio_write32(u32 ea, u32 v) { mmio_write(ea, 4, v, __builtin_return_address(0)); }

static bool split_pair(u32 ea) {
    if (ea > UINT32_MAX - 7u || (ea & 3u)) return false;
    const Device d = device(ea, 4);
    if (d != device(ea + 4, 4)) return false;
    /* Only plain register pairs. No splitting into side-effectful FIFO, DSP, DI,
     * EXI, SI, AI, EFB, interrupt or protection registers. */
    return (d == PI && (ea == 0xCC00300Cu || ea == 0xCC003010u)) ||
           (d == VI && ea >= 0xCC002048u && ea <= 0xCC00206Cu);
}

u64 nx_mmio_read64(u32 ea) {
    if (!split_pair(ea)) at_device(ea, 8, 0, 0, "MMIO64 span not approved for split", __builtin_return_address(0));
    const u32 high = mmio_read(ea, 4, __builtin_return_address(0));
    const u32 low = mmio_read(ea + 4, 4, __builtin_return_address(0));
    return ((u64)high << 32) | low;
}

void nx_mmio_write64(u32 ea, u64 value) {
    const bool gather=ea<=UINT32_MAX-7u && !(ea&3u) && device(ea,4)==FIFO && device(ea+4u,4)==FIFO;
    if (!gather && !split_pair(ea))
        at_device(ea, 8, 1, (u32)(value >> 32), "MMIO64 span not approved for split", __builtin_return_address(0));
    mmio_write(ea, 4, (u32)(value >> 32), __builtin_return_address(0));
    mmio_write(ea + 4, 4, (u32)value, __builtin_return_address(0));
}

void mmio_init(void) {
    memset(io, 0, sizeof io);
    memset(sram, 0, sizeof sram);
    sram[0x13]=4; /* stereo, the default in the working D host */
    sram[1]=4; sram[2]=0xFF; sram[3]=0xF8; /* check/inverse for 4 setting words */
    sram_mode=0; sram_cursor=0;
    ai_last_tb=tb_now(); ai_fraction=0; ai_samples=0;
    wr(0x3000, 4, 0x00010000); /* PI: reset button not pressed */
    wr(DSPCR, 2, 0x0804); /* reset/init marked and the DSP held halted */
    wr(0x5016, 2, 1); /* ARAM ready */
    if (!aram) aram=(u8 *)calloc(1,ARAM_BYTES);
    if (!aram || !dsp_init(aram,ARAM_BYTES)) nx_fail(NULL,0,"DSP/ARAM init failed");
}

void nx_mmio_cleanup(void) {
    nx_dsp_cleanup();
    nx_audio_cleanup();
    nx_gx_cleanup();
    free(aram);
    aram = NULL;
}

static void vi_event(PPCContext *c, u64 n) {
    (void)c;
    ++g_retrace_count;
    u64 lp=nx_lp_ev_begin();
    gx_retrace();
    if(lp)nx_lp_end(NXLP_EV_VI_GX,lp);
    const u16 val = (u16)rd(0x2030, 2);
    lp=nx_lp_ev_begin();
    pad_retrace(c);
    if(lp)nx_lp_end(NXLP_EV_VI_PAD,lp);
    if (val & 0x1000u) {
        wr(0x2030, 2, val | 0x8000u);
        irq_raise(24);
    }
    u64 next = retrace_base + (n + 1) * TB_HZ * 1001u / 60000u;
    u64 now = tb_now();
    if (next + TB_HZ / 10u < now) {
        retrace_base = now;
        n = 0;
        next = now + TB_HZ * 1001u / 60000u;
    }
    ev_schedule(next, vi_event, n + 1);
}

void vi_start_retrace(void) {
    retrace_base = tb_now();
    ev_schedule(retrace_base + TB_HZ * 1001u / 60000u, vi_event, 1);
}
