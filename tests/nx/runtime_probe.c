/* Host assertions for the checked NX bus, generated ABI witness and actual raw ISO loader. */
#include <stdarg.h>
#include <setjmp.h>
#include <stdio.h>
#include "nx.h"
#include "gx/gx_internal.h"
#include "gx_indirect.h"

static jmp_buf trap;
static unsigned trapped, polls, event_n, irq_last, irq_count;
static const char *test;
static struct { u32 ea, data; unsigned size; bool write; } trace[16];
static char fault[512];
static unsigned checks;

#define CHECK(expr) do { ++checks; if (!(expr)) { \
    fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #expr); exit(1); } } while (0)
#define EXPECT_FAULT(action, reason, test_name) do { \
    test = test_name; trapped = 1; \
    if (setjmp(trap) == 0) { action; CHECK(0 && "unexpected success"); } \
    trapped = 0; CHECK(strstr(fault, reason)); \
} while (0)

void nx_checkpoint(PPCContext *c, u32 ea, const char *label) { (void)c; (void)ea; (void)label; }
void nx_aux_check(PPCContext *c) { (void)c; }
void nx_stage(const char *id, const char *fmt, ...) {
    va_list ap; printf("%s: ", id); va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); puts("");
}
void nx_log(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); puts("");
}
_Noreturn void nx_fail(PPCContext *c, u32 ea, const char *fmt, ...) {
    (void)c; (void)ea;
    va_list ap; va_start(ap, fmt); vsnprintf(fault, sizeof fault, fmt, ap); va_end(ap);
    if (trapped) longjmp(trap, 1);
    fprintf(stderr, "Unexpected stop (%s): %s\n", test ? test : "-", fault); exit(1);
}
_Noreturn void nx_bus_fault(u32 ea, u32 width, int write, const void *p) {
    (void)p; nx_fail(NULL, 0, "MEM1 %s %08X/%u", write ? "write" : "read", ea, width);
}
bool nx_controller_connected(unsigned channel) { return channel == 0; }
static PPCContext *test_context;
PPCContext *nx_diagnostic_context(void) { return test_context; }
uintptr_t nx_native_offset(const void *p) { (void)p; return 0; }
static u64 fake_tb;
u64 tb_now(void) { return fake_tb; }
int nx_lp_active,nx_lp_event_active;
u64 nx_lp_polls;
u64 nx_monotonic_ticks(void) { return fake_tb; }
void nx_lp_end(unsigned kind,u64 start){(void)kind;(void)start;}
void nx_lp_io(u64 a,u32 n,u64 s,u64 r){(void)a;(void)n;(void)s;(void)r;}
int nx_lp_bink_enter(PPCContext *c){(void)c;return -1;}
void nx_lp_bink_leave(int slot){(void)slot;}
bool nx_lp_bink_owned(PPCContext *c){(void)c;return false;}
static bool ai_capture; static u64 ai_when,ai_data; static EventFn ai_event;
void irq_raise(u32 n) { irq_last=n; ++irq_count; }
void ev_schedule(u64 at, EventFn fn, u64 data) {
    if(ai_capture){CHECK(!ai_event);ai_when=at;ai_event=fn;ai_data=data;}
}
void nx_mmio_read_trace(u32 ea, unsigned width, const void *p) {
    (void)p; CHECK(event_n < 16); trace[event_n].ea = ea; trace[event_n].size = width;
    trace[event_n++].write = false;
}
void nx_mmio_write_trace(u32 ea, unsigned width, u32 v, const void *p) {
    (void)p; CHECK(event_n < 16); trace[event_n].ea = ea; trace[event_n].data = v;
    trace[event_n].size = width; trace[event_n++].write = true;
}

/* Only this host fixture replaces device submissions; production links deko3d
 * and audout. The actual FIFO decode and MMIO code is executed here. */
static unsigned copies, syncs, audio_calls, flush_fixture_draws;
static bool flush_fixture;
void gxb_draw(int prim,const GXVertex *v,u32 nverts,const u32 *idx,u32 nidx){
    CHECK(flush_fixture && prim==PRIM_TRIS && nverts==8 && nidx==18);
    CHECK(idx[0]==0 && idx[1]==1 && idx[2]==2);
    CHECK(v[0].pos[0]==0 && v[1].pos[0]==(flush_fixture_draws?0.0f:1.0f));
    flush_fixture_draws++;
}
void gxb_efb_copy(u32 bp52,u32 dest){CHECK(bp52==0x4000 && dest==0x1000);copies++;}
void gxb_sync(void){syncs++;}
void gxb_cleanup(void){}
void nx_idle_wait(u32 ms){(void)ms;}
void pad_retrace(PPCContext *c){(void)c;}
void nx_audio_push(u32 addr,u32 bytes){CHECK(addr==0x1000 && bytes==(ai_capture?640u:32u));audio_calls++;}
void nx_audio_cleanup(void){}
static void probe_dispatch(PPCContext *c) { c->r[3] = 0xD6A4B7E1u; }
const PPCFuncEntry g_ppc_funcs[] = {{0x800032B0u, f_800032B0}, {0x81000000u, probe_dispatch}};
const u32 g_ppc_func_count = sizeof g_ppc_funcs / sizeof g_ppc_funcs[0];

static void poll(PPCContext *c) { ++polls; c->r[4] = 0xCCDDu; }

static void helpers(void) {
    PPCContext c = {0};
    ppc_mem_init();
    st64(0x80000007u, UINT64_C(0x0123456789ABCDEF));
    CHECK(ld64(0xC0000007u) == UINT64_C(0x0123456789ABCDEF));
    CHECK(ld32(0x00000009) == 0x456789AB); CHECK(ld16(0x80000008) == 0x2345);
    CHECK(ld8(0x8000000E) == 0xEF); CHECK(ppc_bswap32(0x12345678) == 0x78563412);
    CHECK(rotl32(0x01234567u, 32) == 0x01234567u && rotl32(0x80000000u, 1) == 1);
    CHECK(cntlzw(0) == 32 && cntlzw(0x10000) == 15);
    st8(0x817FFFFFu, 0x95);
    EXPECT_FAULT(st64(0x817FFFFCu, 0), "MEM1 write", "24MiB tail rejection");
    CHECK(ld8(0x817FFFFFu) == 0x95);
    EXPECT_FAULT((void)ld32(0x40000000u), "MEM1 read", "unsupported mirror");
    EXPECT_FAULT((void)ld32(0xFFFFFFFEu), "MEM1 read", "effective address wrap");
    c.f[1].ps0 = 5.5;
    c.f[1].ps1 = -2.0;
    c.gqr[5] = 7u | (1u << 8) | (7u << 16) | (1u << 24);
    psq_st(&c, 1, 0x80000201, 0, 5);
    CHECK(ld16(0x80000201) == 11u && ld16(0x80000203) == 0xFFFCu);
    psq_l(&c, 2, 0x80000201, 0, 5);
    CHECK(c.f[2].ps0 == 5.5 && c.f[2].ps1 == -2.0);
    ppc_call_indirect(&c, 0x32B0u);
    CHECK(c.r[1] == 0x804D2AA0u && c.r[2] == 0x804C2420u && c.r[13] == 0x804BABE0u);
    ppc_call_indirect(&c, 0x81000000u);
    CHECK(c.r[3] == 0xD6A4B7E1u);
    EXPECT_FAULT(ppc_call_indirect(&c, 0x800032B1u), "unresolved indirect target", "unaligned dispatch");
    EXPECT_FAULT(ppc_call_indirect(&c, 0x81000004u), "unresolved indirect target", "lookup exact target");
    g_poll_hook = poll;
    for (unsigned i = 0; i < 1023; ++i) PPC_POLL(&c);
    CHECK(polls == 0 && g_poll_countdown == 1);
    PPC_POLL(&c);
    CHECK(polls == 1 && g_poll_countdown == 1024 && c.r[4] == 0xCCDD);
}

static void mmio(void) {
    mmio_init();
    event_n = 0;
    st64(0xCC00300Cu, UINT64_C(0x0123456789ABCDEF));
    CHECK(event_n == 2 && trace[0].write && trace[1].write &&
          trace[0].ea == 0xCC00300Cu && trace[1].ea == 0xCC003010u &&
          trace[0].size == 4 && trace[1].size == 4 &&
          trace[0].data == 0x01234567u && trace[1].data == 0x89ABCDEFu);
    event_n = 0;
    CHECK(ld64(0xCC00300Cu) == UINT64_C(0x0123456789ABCDEF));
    CHECK(event_n == 2 && !trace[0].write && !trace[1].write &&
          trace[0].ea == 0xCC00300Cu && trace[1].ea == 0xCC003010u);
    st32(0xCC003024u, 0xAA55AA55u);
    event_n = 0;
    EXPECT_FAULT(st64(0xCC003024u, UINT64_MAX), "MMIO64 span", "MMIO64 crossing aperture");
    CHECK(event_n == 0 && ld32(0xCC003024u) == 0xAA55AA55u);
    event_n = 0;
    EXPECT_FAULT((void)ld64(0xCC00300Eu), "MMIO64 span", "unaligned MMIO64");
    EXPECT_FAULT((void)ld64(0xCC005004u), "MMIO64 span", "potential side effects refused at DSP");
    CHECK(event_n == 0);
    st32(0xCC00300Cu,0); /* restore linked WGP after MMIO64 register-pair test */
    st8(0xCC008000u,0x61u);st32(0xCC008000u,0x4B000080u);
    CHECK(BP(0x4B)==0x80);
    st8(0xCC008000u,0x61u);st32(0xCC008000u,0x52004000u);
    CHECK(copies==1 && BP(0x52)==0x4000);
    event_n=0;

}

static void sdk_flush_strip(void) {
    static const u8 vcd[]={0x08,0x50,0x00,0x00,0x02,0x00};
    static const u8 vcd_hi[]={0x08,0x60,0,0,0,0};
    static const u8 vat[]={0x08,0x70,0,0,0,8};
    u8 packet[67]={0x98,0,8};
    gx_fifo_bytes(vcd,sizeof vcd,1);
    gx_fifo_bytes(vcd_hi,sizeof vcd_hi,1);
    gx_fifo_bytes(vat,sizeof vat,1);
    unsigned start=syncs;
    gx_fifo_bytes(packet,19,1);
    CHECK(syncs==start && flush_fixture_draws==0); /* incomplete gather */
    gx_fifo_bytes(packet+19,sizeof packet-19,1);
    CHECK(syncs==start && flush_fixture_draws==0);
    flush_fixture=true;
    packet[11]=0x3F;packet[12]=0x80; /* one distinct x: not the flush strip */
    gx_fifo_bytes(packet,sizeof packet,1);
    CHECK(syncs==start && flush_fixture_draws==1);
    packet[11]=0;packet[12]=0;
    memcpy(ppc_ram_span(0x2000,sizeof packet,1),packet,sizeof packet);
    const u8 dl[]={0x40,0,0,0x20,0,0,0,0,sizeof packet};
    gx_fifo_bytes(dl,sizeof dl,1);
    CHECK(syncs==start && flush_fixture_draws==2); /* not elided in DL */
    flush_fixture=false;
    gx_fifo_flush(); /* true explicit completion boundary remains */
    CHECK(syncs==start+1 && flush_fixture_draws==2);
    const u8 token[]={0x61,0x47,0,0x12,0x34};
    gx_fifo_bytes(token,sizeof token,1);
    CHECK(syncs==start+2 && flush_fixture_draws==2);
}

static void boot_peripherals(void) {
    mmio_init();
    event_n=0;
    st32(0xCC006800,0x200);
    st32(0xCC006810,0);
    st32(0xCC00680C,0x15);
    CHECK((ld32(0xCC00680C)&1)==0 && (ld32(0xCC006800)&8));
    st32(0xCC00680C,0x31);
    CHECK(ld32(0xCC006810)==0);
    event_n=0;
    st32(0xCC006800,0x130);
    st32(0xCC006810,0x20000100);
    st32(0xCC00680C,0x35);
    st32(0xCC006804,0x1000);
    st32(0xCC006808,0x40);
    st32(0xCC00680C,3);
    CHECK(ld32(0x80001000)==0x0004FFF8);
    CHECK((ld32(0xCC00680C)&1)==0 && (ld32(0xCC006800)&8));
    event_n=0;
    st32(0xCC006800,0);
    st32(0xCC006800,0x130);
    st32(0xCC006810,0x20000100);
    st32(0xCC00680C,0x35);
    st32(0xCC006804,0x17FFFE0);
    st32(0xCC006808,0x40);
    event_n=0;
    EXPECT_FAULT(st32(0xCC00680C,3),"MEM1 write","EXI DMA whole span");
    CHECK(event_n==0);
    event_n=0;
    st32(0xCC006480,0);
    st32(0xCC006434,0xC0010301);
    CHECK(ld32(0xCC006480)==0x09000000);
    CHECK((ld32(0xCC006434)&0x80000001u)==0x80000000u && irq_last==20 && irq_count);
    st32(0xCC006480,0);
    st32(0xCC006434,0xC0010303);
    CHECK((ld32(0xCC006434)&0xA0000001u)==0xA0000000u && (ld32(0xCC006438)&0x00080000u));
    CHECK((ld16(0xCC00500A)&0x0804u)==0x0804u);
}

static void aram_tx(u32 mm,u32 ar,u32 raw) {
    event_n=0;
    st32(0xCC005020u,mm);
    st32(0xCC005024u,ar);
    st32(0xCC005028u,raw);
}
static void aram_bink_reference(void) {
    const u32 mm=0x80D8B5A0u, ar=0x009D1F20u, sp=0x8049BA30u;
    PPCContext ctx={0};
    mmio_init();
    event_n=0;
    st16(0xCC00500Au,0x0844u); /* enable AR interrupt */
    memset(ppc_ram_span(mm,32,1),0xA5,32);
    aram_tx(mm,ar,32);
    CHECK(irq_last==6 && ld32(0xCC005028u)==0 && (ld16(0xCC00500Au)&0x20u));
    memset(ppc_ram_span(mm,32,1),0xBA,32);
    ctx.lr=0x80322DC4u;ctx.r[1]=sp;ctx.r[28]=mm;ctx.r[30]=ar;
    st32(sp+0x2Cu,0x80324950u);
    test_context=&ctx;
    const u32 counts[]={0xFFFFFA20u,0xFFFFFA00u};
    for(unsigned i=0;i<2;i++){
        event_n=0;
        st16(0xCC00500Au,0x0864u); /* acknowledge old AR interrupt */
        unsigned prev_irq=irq_count;
        ctx.r[31]=counts[i];
        aram_tx(mm,ar,counts[i]);
        CHECK(ld32(0xCC005028u)==0x80000000u && (ld16(0xCC00500Au)&0x20u));
        CHECK(irq_last==6 && irq_count==prev_irq+1);
        for(unsigned j=0;j<32;j++)CHECK(ld8(mm+j)==0xBAu);
    }
    aram_tx(mm,ar,0x80000020u);
    for(unsigned j=0;j<32;j++)CHECK(ld8(mm+j)==0xA5u);
    st32(sp+0x2Cu,0x8032497Cu);
    ctx.r[31]=counts[0];
    unsigned prev_irq=irq_count;
    EXPECT_FAULT(aram_tx(mm,ar,counts[0]),"out-of-range ARAM DMA","same raw count from another caller");
    CHECK(irq_count==prev_irq);
    st32(sp+0x2Cu,0x80324950u);
    ctx.r[31]=0xFFFFFA40u;
    EXPECT_FAULT(aram_tx(mm,ar,ctx.r[31]),"out-of-range ARAM DMA","unknown underflow even from ARQ");
    CHECK(irq_count==prev_irq);
    test_context=NULL;event_n=0;
    nx_mmio_cleanup();
}

static void indirect_tev_dependencies(void) {
    u32 bp[256]={0};
    GXTevPlan p;
    bp[0]=0x10012u; bp[0x28]=0x3C9u; bp[0x10]=0x270u; bp[0x27]=7u;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_OK && p.stages==1 && p.maps==0x82u);
    bp[0]=0x12u;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_OK && p.stages==0 && p.maps==2u);
    bp[0]=0x20412u; bp[0x11]=(1u<<20)|0x271u; bp[0x27]|=6u<<6;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_OK && p.stages==3 && p.maps==0xC2u);
    bp[0x11]=7u<<13;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_IND_WRAP && p.fault_stage==1);
    bp[0x11]=0x1A70u;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_IND_MATRIX && p.fault_stage==1);
    bp[0x11]=0x273u;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_IND_REFERENCE && p.fault_stage==1);
    bp[0x11]=0; bp[0]=0x50012u;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_IND_COUNT);
    bp[0]=0x10019u;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_IND_TEXGEN_COUNT);
    bp[0]=0x10012u; bp[0x10]=(1u<<19)|0x270u;
    bp[0x81]=2u<<5; bp[0x85]=16u<<8; bp[0x89]=7u;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_IND_LOD && p.fault_stage==0);
    bp[0x85]=0;
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_OK && p.stages==1 && p.maps==0x82u);
    bp[0]=0x12u; bp[0x10]=(1u<<20)|(6u<<13);
    CHECK(gx_tev_plan(bp,&p)==GX_TEV_OK && p.stages==1 && p.maps==2u);
}

/* Actual adapted DSP/SPU control + real NX AI DMA event, no host audio. */
static void ai_cadence(void) {
    test="DSP control and 200 Hz real AI DMA cadence";
    ppc_mem_init();mmio_init();event_n=0;
    const u32 ctrl=0xCC00500Au;
    const unsigned irq0=irq_count, pcm0=audio_calls;
    CHECK((ld16(ctrl)&0x0C07u)==0x0804u);
    st16(ctrl,0x0914u);                         /* INIT/HALT unchanged; DSP + AI IRQ enables */
    CHECK((ld16(ctrl)&0x0D17u)==0x0914u);
    st32(0xCC005030u,0x00001000u);
    ai_capture=true;
    st16(0xCC005036u,0x8014u);                 /* 20*32 B: 160 frames @32 kHz */
    CHECK(ai_event&&ai_when==0u);
    for(unsigned i=0;i<8;i++){
        event_n=0;
        CHECK(ai_when==i*(TB_HZ/200u));
        fake_tb=ai_when;
        EventFn fn=ai_event;ai_event=NULL;fn(NULL,ai_data);
        CHECK(irq_last==5u&&irq_count==irq0+i+1u&&audio_calls==pcm0+i+1u);
        CHECK((ld16(ctrl)&0x0D1Fu)==0x091Cu);
        const u16 v=(ld16(ctrl)&0xFF5Fu)|8u;   /* exact guest f_80344134 ACK form */
        st16(ctrl,v);
        CHECK((ld16(ctrl)&0x0D1Fu)==0x0914u);
    }
    st16(0xCC005036u,0u);
    EventFn stale=ai_event;ai_event=NULL;stale(NULL,ai_data);
    CHECK(!ai_event&&irq_count==irq0+8u&&audio_calls==pcm0+8u);
    st16(ctrl,0x0915u);                         /* RESET strobe readback clears */
    CHECK((ld16(ctrl)&0x0C07u)==0x0804u);
    ai_capture=false;fake_tb=0;event_n=0;
    nx_mmio_cleanup();
}
int main(int argc, char **argv) {
    ai_cadence();
    indirect_tev_dependencies();
    helpers();
    mmio();
    sdk_flush_strip();
    boot_peripherals();
    aram_bink_reference();
    if (argc == 2) {
        nx_load_disc(argv[1]);
        CHECK(nx_load_guest_ram() == 0x80003154u);
        CHECK(ld32(0x80000020u) == 0x0D15EA5Eu);
        CHECK(ld32(0x80000028u) == MEM_SIZE && ld32(0x800000F0u) == MEM_SIZE);
        CHECK(ld32(0x80000034u) == 0x817FC940u && ld32(0x80000038u) == 0x817FE940u);
        CHECK(ld32(0x800000F8u) == 162000000u && ld32(0x800000FCu) == 486000000u);
        CHECK(ld32(0x80003154u) != 0u);
        CHECK(!disc_read(UINT64_MAX, fault, 1));
        EXPECT_FAULT(nx_dvd_read_notice(0x2A460400u, 0x20, NULL), "Loader.rel", "first reached REL read");
        disc_close();
    }
    free(g_mem);
    printf("PASS %u NX runtime assertions (host)\n", checks);
    return 0;
}
