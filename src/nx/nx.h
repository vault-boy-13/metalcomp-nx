#pragma once
#include <stdbool.h>
#include "rt.h"
#include "nx_host.h"

#define NX_APP "sdmc:/switch/metalcomp-nx"
#define NX_DISC NX_APP "/game/game.iso"
#define NX_LOG NX_APP "/logs/last-boot.log"

void nx_stage(const char *id, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
void nx_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
uintptr_t nx_native_offset(const void *p);
void nx_aux_check(PPCContext *c);
void nx_guest_clock_init(void);
bool nx_hash_region(u64 begin, u64 length, u8 out[32], bool progress);
void nx_dvd_read_notice(u64 offset, u32 len, PPCContext *c);
void nx_load_disc(const char *path);
u32 nx_load_guest_ram(void);
void nx_mmio_write_trace(u32 ea, unsigned width, u32 v, const void *at);
void nx_mmio_read_trace(u32 ea, unsigned width, const void *at);
void nx_mmio_cleanup(void);
void nx_audio_push(u32 addr,u32 bytes);
void nx_audio_cleanup(void);
void nx_audio_report(void);
void nx_audio_sync_smoke(void);
extern unsigned nx_movie_pcm_epoch;
static inline bool nx_movie_pcm_active(void){
    return __atomic_load_n(&nx_movie_pcm_epoch,__ATOMIC_ACQUIRE)!=0;
}
void nx_movie_pcm_enable_live_voice(void);
void nx_movie_pcm_open(PPCContext *c,const char *path);
void nx_movie_pcm_opened(PPCContext *c);
void nx_movie_pcm_bink(u32 state,u32 bytes);
void nx_movie_pcm_mix(u32 ea);
void nx_movie_pcm_aram(u32 mm,u32 ar,const u8 *p,u32 len);
void nx_movie_pcm_dsp_write(u32 off,const u8 *p,u32 len);
void nx_movie_pcm_dsp_time(u64 steps,u64 clipped,u64 halted);
void nx_movie_pcm_ai(u32 off,const u8 *p,u32 len);
void nx_movie_pcm_fixture_begin(u32 off,u32 n);
void nx_movie_pcm_fixture_producer(u32 off,u32 n);
void nx_movie_pcm_fixture_end(unsigned transfers,unsigned pushes);
unsigned nx_dsp_pcm_fixture_copy(u32 off,const u8 *p,u32 n);
void nx_dsp_cadence_smoke(void);
void nx_dsp_voice_pc_begin(void);
void nx_dsp_voice_pc_end(void);
bool nx_mmio_live_ai_fixture_ready(void);
void nx_card_cleanup(void);
void nx_gpu_take_display(void);
void nx_gpu_progress(void);
u64 nx_gx_present_count(void);
void nx_gx_vi_fence_counts(u64 *idle,u64 *busy);
void nx_gpu_texture_smoke(void);
bool nx_controller_connected(unsigned channel);
typedef struct { bool connected; u16 buttons; s8 sx,sy,cx,cy; u8 tl,tr; } NXPadSample;
NXPadSample nx_pad_snapshot(void);
void nx_start_guest(PPCContext *c, u32 entry, PPCFunc fn);
_Noreturn void nx_guest_exit(PPCContext *c, int code, const char *reason);
PPCContext *nx_diagnostic_context(void);
void nx_sched_cleanup(void);
void nx_sched_state(void);
void nx_sched_check(void);
u64 nx_monotonic_ticks(void);
u64 nx_ticks_hz(void);
void nx_idle_wait(u32 ms);
/* Read-only Ryubing loading phase counters; inactive without a QA marker. */
extern int nx_lp_active;
enum {
    NXLP_GX_WAIT, NXLP_ACQUIRE, NXLP_PRESENT, NXLP_XFB_CPU,
    NXLP_ASSET, NXLP_BINK_IMAGE, NXLP_POLL, NXLP_BINK_POLL, NXLP_BINK_EVENT, NXLP_TEX_TOTAL, NXLP_TEX_DECODE,
    NXLP_EV_AUDIO, NXLP_EV_FLUSH, NXLP_EV_RELEASE, NXLP_EV_APPEND, NXLP_EV_CONTAINS,
    NXLP_EV_VI_GX, NXLP_EV_VI_PAD, NXLP_EV_DSP_LOCK, NXLP_SPAN_COUNT
};
static inline u64 nx_lp_begin(void) { return nx_lp_active ? nx_monotonic_ticks() : 0; }
void nx_lp_end(unsigned kind,u64 start);
extern int nx_lp_event_active;
extern u64 nx_lp_deliver[2],nx_lp_dsp[4];
void nx_lp_event_note(EventFn fn,u32 irq_plus1,bool bink,u64 start);
static inline u64 nx_lp_ev_begin(void) { return nx_lp_event_active ? nx_monotonic_ticks() : 0; }
void nx_lp_open(void);
void nx_lp_close(void);
int nx_lp_bink_enter(PPCContext *c);
void nx_lp_bink_leave(int slot);
bool nx_lp_bink_owned(PPCContext *c);
void nx_lp_io(u64 offset,u32 bytes,u64 before_seek,u64 before_read);
extern u64 nx_lp_polls;
static inline u64 nx_lp_poll_begin(void) {
    if(!nx_lp_active)return 0;
    return (!(++nx_lp_polls&255u))?nx_monotonic_ticks():0;
}

bool nx_fiber_selftest(void);
