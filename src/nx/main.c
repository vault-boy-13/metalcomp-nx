/* Metalcomp NX: private, diagnostic-only GameCube AOT boot. */
#include <switch.h>
#include <errno.h>
#include <inttypes.h>
#include <setjmp.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <unistd.h>
#include "nx.h"
#include "fiber.h"
#include "boot_pin.h"

int g_verbose = 1;
enum { RECENT_COUNT = 32, LOG_LIMIT = 256 * 1024, LOG_RESERVE = 16 * 1024, BOOT_WATCHDOG_SECONDS = 30 };
static FILE *log_file;
static unsigned log_bytes, recent_id, early_mmio, last_guest_pc;
static const char *stage = "start";
static const char *last_action;
static jmp_buf startup_error;
static NxFiber boot_fiber;
static NxFiberFrame supervisor, stopped;
static PadState pad;
static bool recovering, inside_guest, done;
static int outcome;
static u64 guest_begin, last_ui;
static bool ui_up;
static char last_stop[640];

typedef struct {
    u64 tick;
    const char *label;
    uintptr_t native;
    u32 ea, value;
    u8 width, write;
} Trace;
static Trace recent[RECENT_COUNT];

static void remember(Trace e) {
    e.tick = tb_now();
    recent[recent_id++ % RECENT_COUNT] = e;
}

extern const char _start[];
uintptr_t nx_native_offset(const void *p) {
    uintptr_t offset = (uintptr_t)p - (uintptr_t)_start;
    return offset < 0x20000000u ? offset : 0;
}

static void log_line(const char *s, bool screen) {
    if (screen && ui_up) printf("%s\n", s);
    /* Preserve space for the first stop and its register/ring-buffer witness. */
    const unsigned cap = done ? LOG_LIMIT : LOG_LIMIT - LOG_RESERVE;
    if (log_file && log_bytes < cap) {
        size_t n = strlen(s);
        if (n > cap - log_bytes - 1) n = cap - log_bytes - 1;
        if (n && fwrite(s, 1, n, log_file) == n && fputc('\n', log_file) != EOF)
            log_bytes += (unsigned)n + 1;
    }
}

static void log_flush(void) {
    if (log_file) {
        fflush(log_file);
        (void)fsync(fileno(log_file));
    }
}

void nx_log(const char *fmt, ...) {
    char text[768];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    log_line(text, true);
}

void nx_stage(const char *id, const char *fmt, ...) {
    char text[768];
    stage = id;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    nx_log("[%s] %s", stage, text);
    log_flush();
    if (ui_up) consoleUpdate(NULL);
}

/* Preserve event-time samples, not IO inside guest object construction.
 * One guest owner writes/drains this bounded ring. Fault/exit also drain it. */
typedef struct { u64 dvd; u32 target,object,calls,completed,distinct,r3,vi; bool returned; } AssetTrace;
static AssetTrace asset_trace[128];
static unsigned asset_trace_w,asset_trace_r,asset_trace_pressure;
static void asset_trace_flush(void) {
    while(asset_trace_r!=asset_trace_w){
        const AssetTrace *a=&asset_trace[asset_trace_r++%128u];
        nx_log("ASSET %s target=%08X obj=%08X calls=%u completed=%u changed=%u r3=%08X DVD=%llu VI=%u",
               a->returned?"return":"enter",a->target,a->object,a->calls,a->completed,a->distinct,a->r3,
               (unsigned long long)a->dvd,a->vi);
    }
    if(asset_trace_pressure){
        nx_log("ASSET trace missed=%u (bounded diagnostic ring was full)",asset_trace_pressure);
        asset_trace_pressure=0;
    }
}
void nx_load_object_trace(PPCContext *c, u32 target, u32 object, int returned) {
    extern u64 g_dvd_bytes;
    static u32 calls, completed, distinct, previous;
    if (!returned) {
        ++calls;
        if (previous != object) ++distinct;
        previous = object;
    } else ++completed;
    if (calls <= 4 || !(calls & 15u)) {
        if(asset_trace_w-asset_trace_r>=128u){++asset_trace_pressure;return;}
        asset_trace[asset_trace_w++%128u]=(AssetTrace){g_dvd_bytes,target,object,calls,completed,distinct,c->r[3],
                                                      g_retrace_count,returned!=0};
    }
}

/* Only called by the opt-in pinned Bink fill compiler overlay. */
void nx_note_bink_video_clear(u32 words) {
    static u64 calls, bytes;
    ++calls;
    bytes+=(u64)words*4u;
    if((calls&(calls-1u))==0u)
        nx_log("BINK MEM1 clear: batched calls=%llu bytes=%llu",
            (unsigned long long)calls,(unsigned long long)bytes);
}

void nx_checkpoint(PPCContext *c, u32 ea, const char *description) {
    (void)c;
    if (ea) last_guest_pc = ea;
    last_action = description;
    remember((Trace){.label = description, .ea = ea});
}

void nx_mmio_read_trace(u32 ea, unsigned width, const void *at) {
    remember((Trace){.label = "MMIO", .ea = ea, .width = (u8)width, .native = nx_native_offset(at)});
    if (early_mmio++ < 10) nx_log("MMIO read%u %08X", width * 8, ea);
}
void nx_mmio_write_trace(u32 ea, unsigned width, u32 v, const void *at) {
    remember((Trace){.label = "MMIO", .ea = ea, .value = v, .width = (u8)width,
                     .write = 1, .native = nx_native_offset(at)});
    if (early_mmio++ < 10) nx_log("MMIO write%u %08X=%08X", width * 8, ea, v);
}

static void fault_dump(PPCContext *c, u32 exact_pc) {
    nx_log("guest PC: exact=%08X last-entry=%08X (%s)", exact_pc, last_guest_pc,
           last_action ? last_action : "not entered");
    if (c) {
        nx_log("LR=%08X CTR=%08X CR=%08X XER=%08X MSR=%08X FPSCR=%08X",
               c->lr, c->ctr, get_cr(c), get_xer(c), c->msr, c->fpscr);
        for (unsigned i = 0; i < 32; i += 4)
            nx_log("r%02u=%08X r%02u=%08X r%02u=%08X r%02u=%08X", i, c->r[i],
                   i+1, c->r[i+1], i+2, c->r[i+2], i+3, c->r[i+3]);
    }
    nx_sched_state();
    asset_trace_flush();
    unsigned begin = recent_id > RECENT_COUNT ? recent_id - RECENT_COUNT : 0;
    for (unsigned i = begin; i < recent_id; ++i) {
        const Trace *e = &recent[i % RECENT_COUNT];
        char row[180];
        if (e->width) {
            snprintf(row, sizeof row, "TB=%" PRIu64 " %s %s%u %08X %08X native+%08" PRIXPTR,
                     e->tick, e->label, e->write ? "write" : "read",
                     (unsigned)e->width * 8, e->ea, e->value, e->native);
        } else {
            snprintf(row, sizeof row, "TB=%" PRIu64 " %s %08X", e->tick, e->label, e->ea);
        }
        log_line(row, false);
    }
    log_flush();
}

static _Noreturn void finish(void) {
    if (inside_guest) nx_fiber_swap(&stopped, &supervisor);
    if (recovering) longjmp(startup_error, 1);
    abort();
}

_Noreturn void nx_fail(PPCContext *c, u32 ea, const char *fmt, ...) {
    char error[640];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(error, sizeof error, fmt, ap);
    va_end(ap);
    if (!c) c = nx_diagnostic_context();
    outcome = 3;
    done = true;
    snprintf(last_stop,sizeof last_stop,"STOP at %s: %.560s",stage,error);
    nx_log("[STOP at %s] %s", stage, error);
    fault_dump(c, ea);
    nx_log(log_file ? "Send logs/last-boot.log.  Press + to exit." :
                     "SD log unavailable; photograph this screen. Press + to exit.");
    if (ui_up) consoleUpdate(NULL);
    finish();
}

void rt_message(const char *msg) { nx_log("%s", msg); }
_Noreturn void rt_fatal(const char *fmt, ...) {
    char msg[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);
    nx_fail(NULL, 0, "%s", msg);
}

_Noreturn void nx_guest_exit(PPCContext *c, int code, const char *reason) {
    outcome = code;
    done = true;
    snprintf(last_stop,sizeof last_stop,"%s",reason);
    nx_stage("guest-exit", "%s (code %d)", reason, code);
    fault_dump(c, 0);
    finish();
}

_Noreturn void nx_bus_fault(u32 ea, u32 width, int write, const void *at) {
    nx_fail(NULL, 0, "MEM1 %s outside valid 24 MiB/aliases: EA=%08X bytes=%u native+%08" PRIXPTR,
            write ? "write" : "read", ea, width, nx_native_offset(at));
}

void nx_gpu_take_display(void) { if(ui_up){consoleExit(NULL);ui_up=false;} }
void nx_gpu_progress(void) { if(inside_guest)guest_begin=nx_monotonic_ticks(); }

bool nx_controller_connected(unsigned channel) { return channel == 0 && padIsConnected(&pad); }
static s8 axis(s32 v,s32 dead) {
    s32 sign=v<0?-1:1, mag=v<0?-v:v;
    if(mag<=dead)return 0;
    s32 a=(mag-dead)*127/(32767-dead);
    return (s8)(sign*(a>127?127:a));
}
NXPadSample nx_pad_snapshot(void) {
    padUpdate(&pad);
    NXPadSample s={0};
    s.connected=padIsConnected(&pad);
    if(!s.connected)return s;
    u64 b=padGetButtons(&pad);
    if(b&HidNpadButton_A)s.buttons|=0x100;
    if(b&HidNpadButton_B)s.buttons|=0x200;
    if(b&HidNpadButton_X)s.buttons|=0x400;
    if(b&HidNpadButton_Y)s.buttons|=0x800;
    if(b&HidNpadButton_Plus)s.buttons|=0x1000;
    if(b&HidNpadButton_Left)s.buttons|=1;
    if(b&HidNpadButton_Right)s.buttons|=2;
    if(b&HidNpadButton_Down)s.buttons|=4;
    if(b&HidNpadButton_Up)s.buttons|=8;
    if(b&(HidNpadButton_ZR|HidNpadButton_ZL))s.buttons|=0x10;
    if(b&HidNpadButton_L){s.buttons|=0x40;s.tl=255;}
    if(b&HidNpadButton_R){s.buttons|=0x20;s.tr=255;}
    HidAnalogStickState a=padGetStickPos(&pad,0),d=padGetStickPos(&pad,1);
    s.sx=axis(a.x,7849);s.sy=axis(a.y,7849);s.cx=axis(d.x,8689);s.cy=axis(d.y,8689);
    return s;
}

u64 nx_monotonic_ticks(void) { return armGetSystemTick(); }
u64 nx_ticks_hz(void) { return armGetSystemTickFreq(); }
/* Loading2-only and marker-gated; wall spans can overlap when a guest call
 * suspends. Raw I/O and GPU fence measurements are separate from callbacks. */
int nx_lp_active;
typedef struct { u64 ticks, calls; } NxLoadSpan;
static NxLoadSpan nx_lp_spans[NXLP_SPAN_COUNT];
static NxLoadSpan nx_lp_ev_sub[NXLP_SPAN_COUNT-NXLP_EV_AUDIO];
typedef struct { EventFn fn; u32 irq; NxLoadSpan total,bink; } NxLoadEvent;
static NxLoadEvent nx_lp_ev[16];
static u64 nx_lp_ev_unmapped;
int nx_lp_event_active;
u64 nx_lp_deliver[2],nx_lp_dsp[4];
static PPCContext *nx_lp_bink_owners[8];
static u64 nx_lp_bink_missed;
static NxLoadSpan nx_lp_seek[2], nx_lp_read[2]; /* non-MST / MST in own locked disc */
static u64 nx_lp_bytes[2],nx_lp_zero,nx_lp_idle0,nx_lp_cost,nx_lp_windows;
u64 nx_lp_polls;
static bool nx_lp_checked;
extern volatile u64 g_idle_tb;

static u64 nx_lp_us(u64 ticks,u64 hz) {
    return hz?(u64)((__uint128_t)ticks*1000000u/hz):0;
}
static void nx_lp_add(NxLoadSpan *s,u64 ticks) { s->ticks+=ticks; ++s->calls; }

void nx_lp_open(void) {
    if(nx_lp_checked)return;
    nx_lp_checked=true;
    FILE *f=fopen(NX_APP "/qa-mst-profile.enabled","rb");
    if(!f)return;
    char tag[48]={0};
    const bool line=fgets(tag,sizeof tag,f)!=NULL;
    fclose(f);
    tag[strcspn(tag,"\r\n")]=0;
    if(!line||strcmp(tag,"Metalcomp-NX MST timing v1"))
        nx_fail(NULL,0,"invalid explicit MST timing marker");
    volatile u64 sink=0;
    const u64 c0=nx_monotonic_ticks();
    for(unsigned i=0;i<4096;i++){
        const u64 a=nx_monotonic_ticks(),b=nx_monotonic_ticks();
        sink+=b-a;
    }
    const u64 c1=nx_monotonic_ticks(),hz=nx_ticks_hz();
    nx_lp_cost=2u*((c1-c0+4095u)/4096u)+16u; /* deliberately conservative estimate */
    nx_log("[mst-profile-start] 4096 timer pairs ticks=%llu sample_budget_ticks=%llu Hz=%llu poll_sample=1/256",
        (unsigned long long)(c1-c0),(unsigned long long)nx_lp_cost,(unsigned long long)hz);
    if(!hz||nx_lp_cost>hz/100000u){
        nx_log("[mst-profile-abort] estimated overhead per span above 10us; counters disabled");
        return;
    }
    nx_lp_idle0=g_idle_tb;
    nx_lp_zero=nx_monotonic_ticks();
    nx_lp_active=1;
}
void nx_lp_end(unsigned kind,u64 start) {
    if(start&&nx_lp_active&&kind<NXLP_SPAN_COUNT){
        const u64 ticks=nx_monotonic_ticks()-start;
        nx_lp_add(&nx_lp_spans[kind],ticks);
        if(kind>=NXLP_EV_AUDIO&&nx_lp_event_active==2)
            nx_lp_add(&nx_lp_ev_sub[kind-NXLP_EV_AUDIO],ticks);
    }
}
void nx_lp_event_note(EventFn fn,u32 irq_plus1,bool bink,u64 start) {
    if(!start||!nx_lp_active)return;
    const u64 ticks=nx_monotonic_ticks()-start;
    for(unsigned i=0;i<16;++i){
        NxLoadEvent *e=&nx_lp_ev[i];
        if(e->fn&&!(e->fn==fn&&e->irq==irq_plus1))continue;
        if(!e->fn){e->fn=fn;e->irq=irq_plus1;}
        nx_lp_add(&e->total,ticks);
        if(bink)nx_lp_add(&e->bink,ticks);
        return;
    }
    ++nx_lp_ev_unmapped;
}
int nx_lp_bink_enter(PPCContext *c) {
    for(unsigned i=0;i<8;i++){
        if(!nx_lp_bink_owners[i]){nx_lp_bink_owners[i]=c;return (int)i;}
    }
    ++nx_lp_bink_missed;
    return -1;
}
void nx_lp_bink_leave(int slot) {
    if(slot>=0 && slot<8)nx_lp_bink_owners[slot]=NULL;
}
bool nx_lp_bink_owned(PPCContext *c) {
    for(unsigned i=0;i<8;i++)if(nx_lp_bink_owners[i]==c)return true;
    return false;
}
void nx_lp_io(u64 offset,u32 bytes,u64 before_seek,u64 before_read) {
    if(!before_seek||!nx_lp_active)return;
    /* Verified FST range of mettlearms_gc.mst in the owned GM5E7D rev0 image. */
    const unsigned k=offset>=0x41AB3180u && offset<0x57058000u;
    const u64 done=nx_monotonic_ticks();
    nx_lp_add(&nx_lp_seek[k],before_read?before_read-before_seek:done-before_seek);
    if(before_read)nx_lp_add(&nx_lp_read[k],done-before_read);
    nx_lp_bytes[k]+=bytes;
}

static void nx_lp_report(u64 now) {
    if(!nx_lp_active)return;
    const u64 elapsed=now-nx_lp_zero,hz=nx_ticks_hz();
    u64 calls=nx_lp_seek[0].calls+nx_lp_seek[1].calls+nx_lp_read[0].calls+nx_lp_read[1].calls;
    for(unsigned i=0;i<NXLP_SPAN_COUNT;i++)calls+=nx_lp_spans[i].calls;
    for(unsigned i=0;i<16;++i)calls+=nx_lp_ev[i].total.calls*3u;
    calls+=nx_lp_ev_unmapped*3u;
    /* Include even the untimed poll guard and counter in the budget estimate. */
    const u64 permille=elapsed?(u64)((((__uint128_t)calls*nx_lp_cost)+(__uint128_t)nx_lp_polls*8u+(__uint128_t)nx_lp_spans[NXLP_BINK_IMAGE].calls*8u+(__uint128_t)nx_lp_deliver[0]*12u+(__uint128_t)nx_lp_dsp[0]*12u+(__uint128_t)(nx_lp_dsp[2]+nx_lp_dsp[3])*12u)*1000u/elapsed):0;
    nx_log("[mst-profile-io] window=%llu elapsed_us=%llu mst_reads=%llu mst_bytes=%llu mst_seek_us=%llu mst_read_us=%llu other_reads=%llu other_bytes=%llu other_seek_us=%llu other_read_us=%llu overhead_est_permille=%llu",
        (unsigned long long)++nx_lp_windows,(unsigned long long)nx_lp_us(elapsed,hz),
        (unsigned long long)nx_lp_read[1].calls,(unsigned long long)nx_lp_bytes[1],
        (unsigned long long)nx_lp_us(nx_lp_seek[1].ticks,hz),(unsigned long long)nx_lp_us(nx_lp_read[1].ticks,hz),
        (unsigned long long)nx_lp_read[0].calls,(unsigned long long)nx_lp_bytes[0],
        (unsigned long long)nx_lp_us(nx_lp_seek[0].ticks,hz),(unsigned long long)nx_lp_us(nx_lp_read[0].ticks,hz),
        (unsigned long long)permille);
    nx_log("[mst-profile-owner] gx_fences=%llu gx_fence_us=%llu acquire_us=%llu present_us=%llu xfb_cpu_us=%llu asset_calls=%llu asset_wall_us=%llu bink_calls=%llu bink_wall_us=%llu poll_calls=%llu poll_sampled=%llu poll_wall_sampled_us=%llu idle_us=%llu xfb_presents=%llu",
        (unsigned long long)nx_lp_spans[NXLP_GX_WAIT].calls,(unsigned long long)nx_lp_us(nx_lp_spans[NXLP_GX_WAIT].ticks,hz),
        (unsigned long long)nx_lp_us(nx_lp_spans[NXLP_ACQUIRE].ticks,hz),(unsigned long long)nx_lp_us(nx_lp_spans[NXLP_PRESENT].ticks,hz),
        (unsigned long long)nx_lp_us(nx_lp_spans[NXLP_XFB_CPU].ticks,hz),(unsigned long long)nx_lp_spans[NXLP_ASSET].calls,
        (unsigned long long)nx_lp_us(nx_lp_spans[NXLP_ASSET].ticks,hz),(unsigned long long)nx_lp_spans[NXLP_BINK_IMAGE].calls,
        (unsigned long long)nx_lp_us(nx_lp_spans[NXLP_BINK_IMAGE].ticks,hz),(unsigned long long)nx_lp_polls,
        (unsigned long long)nx_lp_spans[NXLP_POLL].calls,(unsigned long long)nx_lp_us(nx_lp_spans[NXLP_POLL].ticks,hz),
        (unsigned long long)nx_lp_us(g_idle_tb-nx_lp_idle0,40500000u),(unsigned long long)nx_gx_present_count());
    nx_log("[mst-profile-split] bink_polls=%llu bink_sched_us=%llu bink_events_us=%llu bink_tracking_missed=%llu tex_calls=%llu tex_prepare_us=%llu tex_decode_calls=%llu tex_decode_us=%llu",
        (unsigned long long)nx_lp_spans[NXLP_BINK_POLL].calls,(unsigned long long)nx_lp_us(nx_lp_spans[NXLP_BINK_POLL].ticks,hz),
        (unsigned long long)nx_lp_us(nx_lp_spans[NXLP_BINK_EVENT].ticks,hz),(unsigned long long)nx_lp_bink_missed,
        (unsigned long long)nx_lp_spans[NXLP_TEX_TOTAL].calls,(unsigned long long)nx_lp_us(nx_lp_spans[NXLP_TEX_TOTAL].ticks,hz),
        (unsigned long long)nx_lp_spans[NXLP_TEX_DECODE].calls,(unsigned long long)nx_lp_us(nx_lp_spans[NXLP_TEX_DECODE].ticks,hz));
    if(nx_lp_spans[NXLP_BINK_IMAGE].calls||nx_lp_spans[NXLP_EV_AUDIO].calls){
        static const char *names[]={"audio","flush","release","append","contains","vi_gx","vi_pad","dsp_lock"};
        _Static_assert(sizeof names/sizeof *names==NXLP_SPAN_COUNT-NXLP_EV_AUDIO,"event span names");
        for(unsigned i=0;i<16&&nx_lp_ev[i].fn;++i){
            const NxLoadEvent *e=&nx_lp_ev[i];
            nx_log("[mst-event] native=%08" PRIXPTR " irq=%d calls=%llu wall_us=%llu bink_calls=%llu bink_us=%llu",
                   nx_native_offset((const void*)e->fn),(int)e->irq-1,
                   (unsigned long long)e->total.calls,(unsigned long long)nx_lp_us(e->total.ticks,hz),
                   (unsigned long long)e->bink.calls,(unsigned long long)nx_lp_us(e->bink.ticks,hz));
        }
        for(unsigned i=0;i<sizeof names/sizeof *names;++i){
            const NxLoadSpan t=nx_lp_spans[NXLP_EV_AUDIO+i],b=nx_lp_ev_sub[i];
            if(t.calls)nx_log("[mst-event-sub] %s calls=%llu wall_us=%llu bink_calls=%llu bink_us=%llu",names[i],
                (unsigned long long)t.calls,(unsigned long long)nx_lp_us(t.ticks,hz),
                (unsigned long long)b.calls,(unsigned long long)nx_lp_us(b.ticks,hz));
        }
        nx_log("[mst-dsp] mailbox_hi=%llu mailbox_empty=%llu same_control=%llu sync_control=%llu",
            (unsigned long long)nx_lp_dsp[0],(unsigned long long)nx_lp_dsp[1],
            (unsigned long long)nx_lp_dsp[2],(unsigned long long)nx_lp_dsp[3]);
        nx_log("[mst-event-count] deliver=%llu recursive=%llu unmapped=%llu",
            (unsigned long long)nx_lp_deliver[0],(unsigned long long)nx_lp_deliver[1],(unsigned long long)nx_lp_ev_unmapped);
    }
    if(elapsed>hz && permille>10u){
        nx_log("[mst-profile-abort] estimated overhead >1%%; sample invalid, counters disabled");
        nx_lp_active=0;
    }
}
void nx_lp_close(void) {
    if(nx_lp_active){nx_lp_report(nx_monotonic_ticks());nx_lp_active=0;}
}

void nx_idle_wait(u32 ms) { svcSleepThread((s64)ms * 1000000); }

void nx_aux_check(PPCContext *c) {
    const u64 now = nx_monotonic_ticks();
    const u64 hz = nx_ticks_hz();
    if (now - last_ui < hz / 60) return;
    last_ui = now;
    if (inside_guest) {
        nx_sched_check();
        static u64 heartbeat;
        if(!heartbeat||now-heartbeat>=hz*10u){
            heartbeat=now;
            nx_log("guest heartbeat last-entry=%08X LR=%08X CTR=%08X MSR=%08X r1=%08X",last_guest_pc,c->lr,c->ctr,c->msr,c->r[1]);
            nx_sched_state();
            extern u64 g_dvd_bytes; static u64 last_dvd_bytes; if(g_dvd_bytes>last_dvd_bytes){guest_begin=now;last_dvd_bytes=g_dvd_bytes;}
    u64 vi_idle,vi_busy;nx_gx_vi_fence_counts(&vi_idle,&vi_busy);
    nx_log("guest progress DVD bytes=%llu FIFO bytes=%llu VI retraces=%u VI idle_fence_elided=%llu VI busy_fenced=%llu",
        (unsigned long long)g_dvd_bytes,(unsigned long long)g_fifo_bytes,g_retrace_count,
        (unsigned long long)vi_idle,(unsigned long long)vi_busy);
            asset_trace_flush();
            nx_audio_report();
            nx_lp_report(now);
            log_flush();
        }
        if (!nx_fiber_ok(&boot_fiber)) nx_fail(c, 0, "bootstrap native stack guard failed");
        if (now - guest_begin > hz * (ui_up ? BOOT_WATCHDOG_SECONDS : 180u))
            nx_fail(c, 0, "bootstrap exceeded %u seconds without actual DVD/draw progress", ui_up?BOOT_WATCHDOG_SECONDS:180u);
    }
    if (!appletMainLoop()) nx_guest_exit(c, 0, "Horizon requested exit");
    padUpdate(&pad);
    if ((ui_up && (padGetButtonsDown(&pad)&HidNpadButton_Plus)) || (!ui_up && (padGetButtons(&pad)&(HidNpadButton_Plus|HidNpadButton_Minus))==(HidNpadButton_Plus|HidNpadButton_Minus))) nx_guest_exit(c,0,"owner requested exit");
}

typedef struct {
    PPCContext *c;
    u32 ea;
    PPCFunc fn;
} GuestStart;

static void do_guest(void *data) {
    const GuestStart args = *(const GuestStart *)data;
    nx_checkpoint(args.c, args.ea, "__start");
    nx_stage("guest-entry", "Enter native AArch64 translation of Gekko __start at %08X", args.ea);
    args.fn(args.c);
    nx_guest_exit(args.c, 0, "recompiled __start returned");
}

void nx_start_guest(PPCContext *c, u32 entry, PPCFunc fn) {
    GuestStart args = {c, entry, fn};
    if (!nx_fiber_init(&boot_fiber, 2u << 20, do_guest, &args))
        nx_fail(c, entry, "could not allocate the native guest boot stack");
    inside_guest = true;
    guest_begin = nx_monotonic_ticks();
    nx_fiber_swap(&supervisor, &boot_fiber.frame);
    inside_guest = false;
    nx_fiber_release(&boot_fiber);
    if (!done) nx_fail(c, entry, "guest continuation returned without an exit reason");
}

static void start_logging(void) {
    const char *const paths[] = {NX_APP, NX_APP "/logs", NX_APP "/saves"};
    for (unsigned i = 0; i < sizeof paths / sizeof paths[0]; ++i) {
        if (mkdir(paths[i], 0777) && errno != EEXIST) {
            nx_log("Cannot create %s (errno %d)", paths[i], errno);
            return;
        }
    }
    log_file = fopen(NX_LOG, "wb");
    if (!log_file) nx_log("Cannot open %s (errno %d); screen only", NX_LOG, errno);
}

static void boot(void) {
    nx_stage("init", "Metalcomp NX %s / inputs+source %s", NX_VERSION, NX_BUILD_TAG);
    nx_log("Diagnostic boot; native GX EFB/XFB bring-up (draw coverage not yet complete).");
    const AppletType type = appletGetAppletType();
    if (type != AppletType_Application && type != AppletType_SystemApplication)
        nx_fail(NULL, 0, "full-memory hbmenu required (applet type %d); use installed-title takeover", type);
    if (!nx_fiber_selftest()) nx_fail(NULL, 0, "AArch64 continuation self-test failed; guest not entered");
    nx_stage("stack-check", "Native stack, nested resume, shared TLS and FP environment OK");
    FILE *fixture=fopen(NX_APP "/qa-gpu-smoke.enabled","rb");
    if(fixture){
        char marker[48]={0};
        const bool has_line=fgets(marker,sizeof marker,fixture)!=NULL;
        fclose(fixture);
        marker[strcspn(marker,"\r\n")]=0;
        if(has_line&&!strcmp(marker,"Metalcomp-NX DSP smoke v1")){
            nx_stage("dsp-smoke","Explicit synthetic DSP worker and audio fixture; no guest game or ISO boot");
            nx_audio_sync_smoke();
            nx_stage("dsp-smoke-pass","Actual native DSP scheduling, IFX bridge and ordered audio tested");
            return;
        }
        if(has_line&&!strcmp(marker,"Metalcomp-NX live MusyX burst v3")){
            nx_movie_pcm_enable_live_voice();
            nx_log("[musyx-fixture] Armed isolated synthetic voice at real initialized MusyX/Bink backend. No movie substitution.");
        }else{
            if(!has_line||strcmp(marker,"Metalcomp-NX GPU smoke v1"))nx_fail(NULL,0,"invalid explicit GPU smoke marker");
            nx_stage("gpu-smoke","Explicit synthetic GPU fixture; no guest game or ISO boot");
            nx_gpu_texture_smoke();
            return;
        }
    }
    nx_load_disc(NX_DISC);
    ppc_mem_init();
    nx_stage("mem1", "Allocated and zeroed %u MiB of guest MEM1", MEM_SIZE >> 20);
    const u32 entry = nx_load_guest_ram();
    nx_lp_open();  /* profile earliest guest MST reads, before Bink */
    nx_guest_clock_init();
    mmio_init();
    PPCContext *c = NULL;
    sched_init_main(&c);
    c->msr = 0x2000u; /* Gekko FP enabled, external interrupts disabled at IPL handoff. */
    g_poll_hook = sched_poll;
    vi_start_retrace();
    if (g_ppc_func_count != 12328) nx_fail(c, entry, "unexpected AOT dispatch size");
    const PPCFunc init_registers = ppc_lookup(0x800032B0u);
    const PPCFunc start = ppc_lookup(entry);
    if (!init_registers || !start || start != f_80003154)
        nx_fail(c, entry, "real entry / register-init missing from the native table");
    PPCContext check = {0};
    init_registers(&check);
    if (check.r[1] != 0x804D2AA0u || check.r[2] != 0x804C2420u || check.r[13] != 0x804BABE0u)
        nx_fail(&check, 0x800032B0u, "actual __init_registers ABI witness failed");
    nx_stage("dispatch", "%u native entries / r1 %08X r2 %08X r13 %08X",
             g_ppc_func_count, check.r[1], check.r[2], check.r[13]);
    nx_start_guest(c, entry, start);
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    consoleInit(NULL);
    ui_up = true;
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    start_logging();
    recovering = true;
    if (setjmp(startup_error) == 0) boot();
    recovering = false;
    nx_sched_cleanup();
    nx_mmio_cleanup();
    nx_card_cleanup();
    if(!ui_up){consoleInit(NULL);ui_up=true;printf("%s\nSee logs/last-boot.log\nPress + to exit\n",last_stop);}
    disc_close();
    free(g_mem);
    g_mem = NULL;
    if (log_file) {
        log_flush();
        fclose(log_file);
        log_file = NULL;
    }
    if (!outcome) nx_log("Press + to exit.");
    while (appletMainLoop()) {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & HidNpadButton_Plus) break;
        consoleUpdate(NULL);
    }
    consoleExit(NULL);
    return outcome;
}
