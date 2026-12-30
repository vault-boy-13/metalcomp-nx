/* Native audout: the original guest owner resamples and submits each PCM
 * block synchronously. An eight-slot device pool is reused only after an
 * explicit libnx playback release. No host staging FIFO, drops or fake PCM. */
#include <switch.h>
#include <malloc.h>
#include "nx.h"

enum { SLOT_COUNT=8, OUT_FRAMES=960, BUF_BYTES=4096, AUDIO_WAIT_NS=20000000 };
static AudioOutBuffer slots[SLOT_COUNT];
static bool busy[SLOT_COUNT],initialized,open;
static s16 output[OUT_FRAMES*2],prev[2];
static unsigned used,phase,peak;
static bool have_prev;
static u64 input_frames,submitted,released,pressure,release_ticks,append_ticks;
static unsigned wait_releases,last_reported;
static u32 fixture_hash;
static bool fixture,fixture_delayed;
static u64 fixture_delay_ticks;
_Static_assert(sizeof output==OUT_FRAMES*4u,"48 kHz native stereo buffer size");

static void check(Result rc,const char *label){
    if(R_FAILED(rc))nx_fail(NULL,0,"audout %s result=%08X",label,rc);
}
static bool retire_device(AudioOutBuffer *ret,u32 count){
    if(!ret){
        if(count)nx_fail(NULL,0,"audout release count without buffer");
        return false;
    }
    for(unsigned i=0;i<SLOT_COUNT;++i)if(ret==&slots[i]){
        if(!busy[i]||!count)nx_fail(NULL,0,"audout release without live generation");
        /* This interface returns one key; no reuse based only on count. */
        busy[i]=false;++released;return true;
    }
    nx_fail(NULL,0,"audout release unknown buffer");
}
static bool query_released(bool wait){
    AudioOutBuffer *buf=NULL;u32 count=0;
    const u64 stamp=nx_monotonic_ticks();
    const Result rc=wait?audoutWaitPlayFinish(&buf,&count,AUDIO_WAIT_NS):
                         audoutGetReleasedAudioOutBuffer(&buf,&count);
    release_ticks+=nx_monotonic_ticks()-stamp;
    if(rc==KERNELRESULT(TimedOut)&&wait)return false;
    check(rc,wait?"wait release":"release");
    return retire_device(buf,count);
}
static unsigned free_slot(void){
    for(unsigned i=0;i<SLOT_COUNT;++i)if(!busy[i])return i;
    return SLOT_COUNT;
}
static void wait_release(void){
    for(unsigned tries=0;tries<8;++tries){
        ++wait_releases;
        if(query_released(true))return;
    }
    nx_fail(NULL,0,"audout device slots stayed full; no PCM overwritten or dropped");
}
static void nx_audio_init(void){
    if(open)return;
    nx_stage("audio-open","AI DMA reached: open native audout");
    check(audoutInitialize(),"initialize");initialized=true;
    if(audoutGetChannelCount()!=2||audoutGetSampleRate()!=48000||audoutGetPcmFormat()!=PcmFormat_Int16)
        nx_fail(NULL,0,"unexpected native PCM format");
    for(unsigned i=0;i<SLOT_COUNT;++i){
        slots[i].buffer=memalign(4096,BUF_BYTES);
        if(!slots[i].buffer)nx_fail(NULL,0,"audio PCM buffer allocation");
        slots[i].buffer_size=BUF_BYTES;slots[i].data_size=OUT_FRAMES*4;
    }
    check(audoutStartAudioOut(),"start");open=true;
    nx_stage("audio-ready","32 kHz BE stereo -> 48 kHz PCM, synchronous native owner, device slots=%u",SLOT_COUNT);
}
static void flush_pcm(void){
    /* The isolated fixture deliberately withholds release observation until
     * the logical pool really fills. The game never takes this branch. */
    const bool fixture_full=fixture&&!fixture_delayed;
    if(submitted&&!fixture_full)(void)query_released(false);
    unsigned i=free_slot();
    if(i==SLOT_COUNT){
        ++pressure;
        if(fixture_full){
            const u64 stamp=nx_monotonic_ticks();
            svcSleepThread(150000000);
            fixture_delay_ticks=nx_monotonic_ticks()-stamp;fixture_delayed=true;
        }
        wait_release();
        i=free_slot();
        if(i==SLOT_COUNT)nx_fail(NULL,0,"audout release did not free a live slot");
    }
    memcpy(slots[i].buffer,output,sizeof output);
    armDCacheFlush(slots[i].buffer,sizeof output);
    const u64 stamp=nx_monotonic_ticks();
    const Result rc=audoutAppendAudioOutBuffer(&slots[i]);
    append_ticks+=nx_monotonic_ticks()-stamp;
    check(rc,"append");
    busy[i]=true;++submitted;used=0;
    if(fixture){
        const u8 *bytes=(const u8*)slots[i].buffer;
        for(unsigned j=0;j<sizeof output;++j)fixture_hash=(fixture_hash^bytes[j])*16777619u;
    }
}
static void emit(s16 l,s16 r){
    output[2*used]=l;output[2*used+1]=r;
    if(++used==OUT_FRAMES){
        const u64 lp=nx_lp_ev_begin();flush_pcm();
        if(lp)nx_lp_end(NXLP_EV_FLUSH,lp);
    }
}
void nx_audio_push(u32 addr,u32 bytes){
    nx_audio_init();const u8 *p=ppc_ram_span(addr,bytes,0);
    if(nx_movie_pcm_active())nx_movie_pcm_ai(addr,p,bytes);
    for(unsigned i=0;i<bytes/4;i++,p+=4){
        s16 v[2]={(s16)((p[2]<<8)|p[3]),(s16)((p[0]<<8)|p[1])};
        for(unsigned j=0;j<2;j++){unsigned a=v[j]<0?-(s32)v[j]:v[j];if(a>peak)peak=a;}
        input_frames++;
        if(!have_prev){prev[0]=v[0];prev[1]=v[1];have_prev=true;continue;}
        while(phase<3){
            emit((s16)(((s32)(3-phase)*(s32)prev[0]+(s32)phase*v[0])/3),
                 (s16)(((s32)(3-phase)*(s32)prev[1]+(s32)phase*v[1])/3));
            phase+=2;
        }
        phase-=3;prev[0]=v[0];prev[1]=v[1];
    }
}
void nx_audio_report(void){
    if(!open||!submitted||submitted==last_reported)return;
    last_reported=(unsigned)submitted;
    const u64 hz=nx_ticks_hz();
    nx_log("AI native PCM blocks=%llu input frames=%llu peak=%u dropped=0 queued=%llu released=%llu pressure=%llu",
        (unsigned long long)submitted,(unsigned long long)input_frames,peak,(unsigned long long)submitted,
        (unsigned long long)released,(unsigned long long)pressure);
    nx_log("[mst-audio-host] release_us=%llu append_us=%llu pending_waits=%u fifo=0",
        (unsigned long long)(hz?(u64)((__uint128_t)release_ticks*1000000u/hz):0),
        (unsigned long long)(hz?(u64)((__uint128_t)append_ticks*1000000u/hz):0),wait_releases);
}
void nx_audio_cleanup(void){
    if(!initialized)return;
    nx_log("AI native PCM shutdown: input=%llu submitted=%llu released=%llu staging=none",
        (unsigned long long)input_frames,(unsigned long long)submitted,(unsigned long long)released);
    if(open)audoutStopAudioOut();
    audoutExit();open=false;initialized=false;
    for(unsigned i=0;i<SLOT_COUNT;i++){free(slots[i].buffer);slots[i].buffer=NULL;busy[i]=false;}
}

/* Private asset-free gate: real DSP/IFX and native audout, with delayed
 * observation after all eight device slots become live. No game opens. */
void nx_audio_sync_smoke(void){
    if(!g_mem)ppc_mem_init();
    enum { OUT_BLOCKS=18, IN_FRAMES=(OUT_BLOCKS*OUT_FRAMES*2/3)+1 };
    const u32 addr=0x100000u;
    u8 *p=malloc(IN_FRAMES*4u);
    if(!p)nx_fail(NULL,0,"PCM handoff fixture allocation failed");
    for(unsigned i=0;i<IN_FRAMES;i++){
        const u16 l=(u16)(i*13u+0x8001u),r=(u16)(i*43u+7u);
        p[4*i]=(u8)(r>>8);p[4*i+1]=(u8)r;p[4*i+2]=(u8)(l>>8);p[4*i+3]=(u8)l;
    }
    mmio_init();
    nx_dsp_cadence_smoke();
    memset(ppc_ram_span(addr,IN_FRAMES*4u,1),0,IN_FRAMES*4u);
    nx_movie_pcm_fixture_begin(addr,IN_FRAMES*4u);
    const unsigned transfers=nx_dsp_pcm_fixture_copy(addr,p,IN_FRAMES*4u);
    if(!transfers||memcmp(p,ppc_ram_span(addr,IN_FRAMES*4u,0),IN_FRAMES*4u))
        nx_fail(NULL,0,"DSP IFX produced incorrect literal fixture PCM");
    free(p);
    nx_movie_pcm_fixture_producer(addr,IN_FRAMES*4u);
    fixture=true;fixture_hash=2166136261u;
    unsigned pushes=0;
    for(unsigned first=0;first<IN_FRAMES;){
        const unsigned n=IN_FRAMES-first<160u?IN_FRAMES-first:160u;
        nx_audio_push(addr+first*4u,n*4u);
        ++pushes;first+=n;
        if(first<IN_FRAMES)svcSleepThread(5000000);
    }
    nx_movie_pcm_fixture_end(transfers,pushes);
    while(released<submitted)wait_release();
    const u64 hz=nx_ticks_hz();
    if(!fixture_delayed||!pressure||!wait_releases||!hz||fixture_delay_ticks<hz/8u||
       submitted!=OUT_BLOCKS||released!=OUT_BLOCKS||!peak||fixture_hash!=0xAEE6BFE4u)
        nx_fail(NULL,0,"synchronous full-device pressure fixture lost continuity");
    nx_audio_cleanup();
    if(open||initialized)nx_fail(NULL,0,"sync audout teardown failed");
    fixture=false;
    nx_log("[audio-sync-pass] q=8 exhausted delayed_release_us=%llu ordered=%llu released=%llu FNV=%08X teardown=closed",
           (unsigned long long)((__uint128_t)fixture_delay_ticks*1000000u/hz),
           (unsigned long long)submitted,(unsigned long long)released,fixture_hash);
}
