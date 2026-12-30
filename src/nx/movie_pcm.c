/* Read-only numerical handoff witness, activated only for a named movie
 * and the isolated fixture. No PCM samples are written or retained. */
#include "nx.h"

enum { PCM_TRACE_SLOTS=128, PCM_RANGE_SLOTS=8,
       PCM_WITNESS_FIXTURE=1, PCM_WITNESS_VUG=2, PCM_WITNESS_LIVE_VOICE=3 };
enum { LIVE_VOICE_BYTES=99840u, LIVE_LEFT=0x2851u, LIVE_RIGHT=0x1349u };
typedef struct { u32 epoch,off,len,nonzero; u64 tb; } DspWrite;
typedef struct { u32 lo,hi,nonzero; u64 tb; } PcmSpan;
static DspWrite writes[PCM_TRACE_SLOTS];
static PcmSpan watched[PCM_RANGE_SLOTS],latest[PCM_RANGE_SLOTS];
unsigned nx_movie_pcm_epoch;
static unsigned serial,mode,write_at,read_at,full;
static bool open_pending, allow_live_voice;
static unsigned live_aram_signature,live_voice_stops;
static u32 fixture_lo,fixture_written,fixture_hi;
static u32 bink_stream,bink_flags;
static u64 bink_jobs,bink_bytes,bink_nz,bink_invalid;
static unsigned bink_peak;
static u64 writes_total,writes_nz,writes_match,mixes,aram_writes,aram_prefix_nz,ai_reads,ai_nz,ai_seen_writer,ai_seen_nonzero;
static u64 dsp_steps,dsp_clipped,dsp_halted;
static unsigned peak,drained,last_mix,last_ai;

static u32 overlap(u32 a,u32 len,u32 low,u32 high) {
    return low<high&&a<high&&len>0&&(u64)a+len>low;
}
static void start(unsigned kind){
    if(__atomic_load_n(&nx_movie_pcm_epoch,__ATOMIC_ACQUIRE))nx_fail(NULL,0,"numeric PCM witness already active");
    memset(watched,0,sizeof watched);memset(latest,0,sizeof latest);
    writes_total=writes_nz=writes_match=mixes=aram_writes=aram_prefix_nz=ai_reads=ai_nz=ai_seen_writer=ai_seen_nonzero=0;
    peak=drained=last_mix=last_ai=live_voice_stops=0;mode=kind;
    open_pending=false;bink_stream=bink_flags=bink_peak=0;
    fixture_lo=fixture_written=fixture_hi=0;
    bink_jobs=bink_bytes=bink_nz=bink_invalid=0;
    __atomic_store_n(&full,0,__ATOMIC_RELAXED);
    __atomic_store_n(&dsp_steps,0,__ATOMIC_RELAXED);
    __atomic_store_n(&dsp_clipped,0,__ATOMIC_RELAXED);
    __atomic_store_n(&dsp_halted,0,__ATOMIC_RELAXED);
    /* Both indexes remain monotonic even if a final old-epoch push races. */
    __atomic_store_n(&read_at,__atomic_load_n(&write_at,__ATOMIC_ACQUIRE),__ATOMIC_RELEASE);
    __atomic_store_n(&nx_movie_pcm_epoch,++serial,__ATOMIC_RELEASE);
}
static bool pcm_ram(u32 ea,u32 len) {
    const u32 band=ea&0xfe000000u,off=ea&0x01ffffffu;
    return (!band||band==0x80000000u||band==0xc0000000u)&&off<MEM_SIZE&&len<=MEM_SIZE-off;
}
static unsigned pcm_peak(const u8 *p,u32 len,unsigned bits) {
    unsigned max=0;
    for(u32 i=0;i<len;i+=bits==16u?2u:1u){
        /* The original 8-bit MusyX callback 80367484 maps (byte-128)<<8. */
        const s32 v=bits==16u?(s16)((p[i]<<8)|p[i+1]):((s32)p[i]-128)*256;
        const unsigned mag=v<0?(unsigned)-v:(unsigned)v;
        if(mag>max)max=mag;
    }
    return max;
}
void nx_movie_pcm_bink(u32 state,u32 bytes) {
    if(!nx_movie_pcm_active()||!bytes||state!=bink_stream||!state)return;
    /* Original lock callback 80367DA8 returns base+write_offset and a
     * contiguous range. 80367DE0 commits exactly that still-unmoved span. */
    if(!pcm_ram(state,0xbcu)){++bink_invalid;return;}
    const u32 base=ld32(state+0x84u),capacity=ld32(state+0x8cu),at=ld32(state+0x98u);
    const unsigned bits=ld32(state+0x70u);
    if(!base||!capacity||capacity>0x100000u||!pcm_ram(base,capacity)||
       at>=capacity||bytes>capacity-at||(bits!=8u&&bits!=16u)||(bits==16u&&((at|bytes)&1u))){
        ++bink_invalid;
        if(bink_invalid<=2u)nx_log("[pcm-bink-invalid] base=%08X size=%u at=%u commit=%u bits=%u",
            base,capacity,at,bytes,bits);
        return;
    }
    const unsigned pk=pcm_peak(ppc_ram_span(base+at,bytes,0),bytes,bits);
    ++bink_jobs;bink_bytes+=bytes;
    if(pk)++bink_nz;
    if(pk>bink_peak)bink_peak=pk;
    if(bink_jobs<=3u||(pk&&bink_nz==1u))nx_log(
        "[pcm-bink-commit] voice=%08X state=%08X at=%u bytes=%u bits=%u peak=%u queued_free=%u TB=%llu",
        ld32(state+0x80u),state,at,bytes,bits,pk,ld32(state+0xb8u),(unsigned long long)tb_now());
}
static void watch(u32 off,u32 len) {
    if(!len||off>=MEM_SIZE||len>MEM_SIZE-off)return;
    for(unsigned i=0;i<PCM_RANGE_SLOTS;i++){
        PcmSpan *a=&watched[i];
        if(a->lo==off&&a->hi==off+len)return;
        if(!a->hi){a->lo=off;a->hi=off+len;return;}
    }
}
void nx_movie_pcm_mix(u32 ea) {
    if(!nx_movie_pcm_active())return;
    if((ea&0xfe000000u)!=0x80000000u && (ea&0xfe000000u)!=0xc0000000u && ea>=MEM_SIZE)return;
    const u32 off=ea&0x01FFFFFFu;
    if(off>MEM_SIZE-640u)return;
    ++mixes;watch(off,640u);
    if(mixes<=8u&&last_mix!=off){
        last_mix=off;nx_log("[pcm-mix] job=%llu dest=%08X size=640 TB=%llu",
            (unsigned long long)mixes,off,(unsigned long long)tb_now());
    }
}
void nx_movie_pcm_aram(u32 mm,u32 ar,const u8 *p,u32 len){
    if(!nx_movie_pcm_active())return;
    ++aram_writes;
    if(mode==PCM_WITNESS_LIVE_VOICE){
        unsigned hits=0;
        const u32 n=len<256u?len:256u;
        for(u32 i=0;i+1u<n;i+=2u){
            const u16 word=(u16)((p[i]<<8u)|p[i+1u]);
            hits+=word==LIVE_LEFT||word==LIVE_RIGHT||word==(u16)-LIVE_LEFT||word==(u16)-LIVE_RIGHT;
        }
        live_aram_signature+=hits;
        if(hits&&live_aram_signature==hits)
            nx_log("[musyx-fixture-aram] MEM1=%08X ARAM=%08X size=%u signature_words=%u",mm,ar,len,hits);
    }
    unsigned n=len<64u?len:64u;
    while(n&&!*p){++p;--n;}
    aram_prefix_nz+=!!n;
    if(aram_writes<=4u)nx_log("[pcm-aram] MEM1=%08X ARAM=%08X size=%u prefix_nonzero=%u",mm,ar,len,!!n);
}
void nx_movie_pcm_dsp_write(u32 off,const u8 *p,u32 len){
    const unsigned e=__atomic_load_n(&nx_movie_pcm_epoch,__ATOMIC_ACQUIRE);
    if(!e||!len)return;
    const unsigned w=__atomic_load_n(&write_at,__ATOMIC_RELAXED);
    if(w-__atomic_load_n(&read_at,__ATOMIC_ACQUIRE)>=PCM_TRACE_SLOTS){
        __atomic_add_fetch(&full,1u,__ATOMIC_RELAXED);return;
    }
    unsigned nonzero=0;
    for(unsigned i=0;i<len;i++) nonzero+=p[i]!=0; /* true copied bytes, never audio contents */
    writes[w%PCM_TRACE_SLOTS]=(DspWrite){e,off,len,nonzero,tb_now()};
    __atomic_store_n(&write_at,w+1u,__ATOMIC_RELEASE);
}
void nx_movie_pcm_dsp_time(u64 steps,u64 clipped,u64 halted) {
    if(steps)__atomic_add_fetch(&dsp_steps,steps,__ATOMIC_RELAXED);
    if(clipped)__atomic_add_fetch(&dsp_clipped,clipped,__ATOMIC_RELAXED);
    if(halted)__atomic_add_fetch(&dsp_halted,halted,__ATOMIC_RELAXED);
}
static void drain(unsigned e,u64 now) {
    unsigned r=__atomic_load_n(&read_at,__ATOMIC_RELAXED);
    const unsigned w=__atomic_load_n(&write_at,__ATOMIC_ACQUIRE);
    for(;r!=w;r++){
        const DspWrite a=writes[r%PCM_TRACE_SLOTS];
        if(a.epoch!=e)continue;
        /* A raced DSP copy may publish after the AI callback's timestamp.
         * Leave it for the next exact consumer observation. */
        if(a.tb>now)break;
        ++writes_total;writes_nz+=!!a.nonzero;
        if(mode==PCM_WITNESS_FIXTURE&&a.off==fixture_written&&a.off<=fixture_hi&&
           a.len<=fixture_hi-a.off&&a.nonzero)fixture_written+=a.len;
        bool matched=false;
        for(unsigned j=0;j<PCM_RANGE_SLOTS;j++){
            const PcmSpan *k=&watched[j];
            if(!overlap(a.off,a.len,k->lo,k->hi))continue;
            matched=true;latest[j]=(PcmSpan){a.off,a.off+a.len,a.nonzero,a.tb};
        }
        writes_match+=matched;
        if(drained<12u&&(matched||writes_total<=4u)){
            ++drained;nx_log("[pcm-dsp-write] MEM1=%08X size=%u nzbytes=%u matched=%u TB=%llu",
                a.off,a.len,a.nonzero,matched,(unsigned long long)a.tb);
        }
    }
    __atomic_store_n(&read_at,r,__ATOMIC_RELEASE);
}
static void report(const char *tag){
    nx_log("[pcm-bink-path] %s commits=%llu bytes=%llu nonzero=%llu peak=%u unreadable=%llu",
        tag,(unsigned long long)bink_jobs,(unsigned long long)bink_bytes,
        (unsigned long long)bink_nz,bink_peak,(unsigned long long)bink_invalid);
    nx_log("[pcm-path] %s mix_jobs=%llu ARAM=%llu ARAM_nzprefix=%llu dsp_write=%llu dsp_nz=%llu dsp_matched=%llu ai_reads=%llu ai_nz=%llu ai_after_writer=%llu ai_after_nz_writer=%llu peak=%u untracked=%u",
       tag,(unsigned long long)mixes,(unsigned long long)aram_writes,(unsigned long long)aram_prefix_nz,
       (unsigned long long)writes_total,(unsigned long long)writes_nz,(unsigned long long)writes_match,
       (unsigned long long)ai_reads,(unsigned long long)ai_nz,(unsigned long long)ai_seen_writer,
       (unsigned long long)ai_seen_nonzero,peak,__atomic_load_n(&full,__ATOMIC_RELAXED));
    nx_log("[pcm-clock] steps=%llu clipped=%llu halted=%llu",
       (unsigned long long)__atomic_load_n(&dsp_steps,__ATOMIC_RELAXED),
       (unsigned long long)__atomic_load_n(&dsp_clipped,__ATOMIC_RELAXED),
       (unsigned long long)__atomic_load_n(&dsp_halted,__ATOMIC_RELAXED));
}
void nx_movie_pcm_ai(u32 off,const u8 *p,u32 len) {
    const unsigned e=__atomic_load_n(&nx_movie_pcm_epoch,__ATOMIC_ACQUIRE);
    if(!e||!len)return;
    const u64 tb=tb_now();
    watch(off,len);drain(e,tb);
    const unsigned pk=pcm_peak(p,len&~1u,16u);
    bool writer=false,nz_writer=false;
    for(unsigned j=0;j<PCM_RANGE_SLOTS;j++){
        const PcmSpan *a=&latest[j];
        if(!overlap(off,len,a->lo,a->hi))continue;
        writer=true;nz_writer|=a->nonzero!=0;
    }
    if(mode==PCM_WITNESS_FIXTURE&&off>=fixture_lo&&off<=fixture_written&&len<=fixture_written-off)
        writer=nz_writer=true;
    ++ai_reads; ai_nz+=!!pk;ai_seen_writer+=writer;ai_seen_nonzero+=nz_writer;
    if(pk>peak)peak=pk;
    if((ai_reads<=8u&&off!=last_ai)||ai_reads==1u){
        last_ai=off;
        nx_log("[pcm-ai-read] addr=%08X size=%u peak=%u writer=%u writer_nonzero=%u TB=%llu",
            off,len,pk,writer,nz_writer,(unsigned long long)tb);
    }
    if(!(ai_reads%400u)&&mode==PCM_WITNESS_VUG)report("VUG");
}
void nx_movie_pcm_enable_live_voice(void){allow_live_voice=true;}

/* Use the original game owner, installed backend and stream callbacks.
 * Only for a diagnostic that ends before the trackless loading movie opens.
 * These artificial samples are not extracted from any game file. */
static void live_voice_poll(PPCContext *c,u64 span){
    const u64 t=nx_monotonic_ticks();
    do{sched_poll(c);nx_idle_wait(1);}while(nx_monotonic_ticks()-t<span);
}
static u32 live_voice_alloc(PPCContext *c,PPCFunc alloc,u32 size){
    c->r[3]=size;c->r[4]=32u;alloc(c);
    const u32 ptr=c->r[3];
    if(!ptr||(ptr&31u)||!pcm_ram(ptr,size))
        nx_fail(c,0,"live MusyX synthetic guest allocation rejected size=%u address=%08X",size,ptr);
    memset(ppc_ram_span(ptr,size,1),0,size);
    return ptr;
}
typedef struct { u32 slot,mate,v0,v1,pb0,pb1; } LiveVoiceSlots;
static LiveVoiceSlots live_voice_slots(const PPCContext *c,u32 st){
    const u32 id=ld32(st+0x80u), table=0x80457a30u;
    LiveVoiceSlots a={0,0,UINT32_MAX,UINT32_MAX,0,0};
    for(unsigned j=0;j<8u;++j){
        const u32 ea=table+j*100u;
        if(ld8(ea+0x0cu)&&ld32(ea+4u)==id){a.slot=ea;break;}
    }
    const u32 next=a.slot?ld32(a.slot):UINT32_MAX;
    if(next!=UINT32_MAX)for(unsigned j=0;j<8u;++j){
        const u32 ea=table+j*100u;
        if(ld8(ea+0x0cu)&&ld32(ea+4u)==next){a.mate=ea;break;}
    }
    if(a.slot)a.v0=ld32(a.slot+0x4cu);
    if(a.mate)a.v1=ld32(a.mate+0x4cu);
    if(c->r[13]!=0x804babe0u)return a;
    const u32 base=ld32(c->r[13]-0x898u);
    if(base&&pcm_ram(base,64u*248u)){
        if(a.v0<64u)a.pb0=base+248u*a.v0;
        if(a.v1<64u)a.pb1=base+248u*a.v1;
    }
    return a;
}
void nx_movie_pcm_voice_stop(PPCContext *c){
    const u32 st=bink_stream,ea=c->r[3];
    if(!st||!pcm_ram(st,0xbcu)||!pcm_ram(ea,248u)||!ld8(ea+0xf0u))return;
    const LiveVoiceSlots a=live_voice_slots(c,st);
    if(ea!=a.pb0 && ea!=a.pb1)return;
    const unsigned n=++live_voice_stops;
    if(n>4u)return;
    const u32 hw=ld32(ea),slot=ea==a.pb0?a.slot:a.mate;
    nx_log("[pcm-stream-stop] witness=%u caller=%08X index=%u SDK=%u flags=%08X "
           "sample=%u/%u loopLen=%u hwAddress=%08X base=%08X fmt=%u PBactive=%u "
           "SDK_cursor=%u ringR=%u ringW=%u free=%u gain=%u commits=%llu ARAM=%llu AI_nz=%llu TB=%llu",
           mode,c->lr,ea==a.pb0?a.v0:a.v1,ld8(slot+0x0cu),ld32(ea+0xf0u),
           ld32(ea+0xdcu),ld32(ea+0x84u),ld32(ea+0x8cu),ld32(ea+0x20u),ld32(ea+0x78u),
           ld8(ea+0x90u),hw&&pcm_ram(hw,0x100u)?ld16(hw+0x0eu):0u,
           ld32(slot+0x20u),ld32(st+0x9cu),ld32(st+0x98u),ld32(st+0xb8u),ld32(st+0x78u),
           (unsigned long long)bink_jobs,(unsigned long long)aram_writes,
           (unsigned long long)ai_nz,(unsigned long long)tb_now());
    if(c->lr==0x8035ead4u)
        nx_log("[pcm-stream-budget] caller=%08X modeled_cost=%u bus=%u threshold=%u",
               c->lr,c->r[23],ld32(0x800000f8u),ld32(0x800000f8u)/400u);
}
static void live_voice_row(PPCContext *c,u32 st,unsigned step,u32 goal){
    const LiveVoiceSlots a=live_voice_slots(c,st);
    const u32 slot=a.slot,partner=a.mate,voice=a.v0,mate=a.v1;
    const unsigned f=a.pb0?(ld32(a.pb0+0xf0u)>>8):0u,
                   f2=a.pb1?(ld32(a.pb1+0xf0u)>>8):0u;
    nx_log("[musyx-fade] step=%u requested=%u effective=%u on=%u pause=%u threshold=%u read=%u write=%u free=%u SDK=%u/%u DSP=%08X/%08X flags=%06X/%06X ARAM=%llu AI_nz=%llu TB=%llu",
        step,goal,ld32(st+0x78u),ld32(st+0x60u),ld32(st+0xb4u),ld32(st+0xa4u),
        ld32(st+0x9cu),ld32(st+0x98u),ld32(st+0xb8u),slot?ld8(slot+0x0cu):0u,
        partner?ld8(partner+0x0cu):0u,voice,mate,f,f2,(unsigned long long)aram_writes,
        (unsigned long long)ai_nz,(unsigned long long)tb_now());
    if(a.pb0&&a.pb1)
        nx_log("[musyx-stream-cursor] step=%u software=%u/%u hardware=%08X/%08X base=%08X/%08X sample=%u/%u limit=%u/%u",
            step,ld32(slot+0x20u),ld32(partner+0x20u),ld32(a.pb0+0x20u),ld32(a.pb1+0x20u),
            ld32(a.pb0+0x78u),ld32(a.pb1+0x78u),ld32(a.pb0+0xdcu),ld32(a.pb1+0xdcu),
            ld32(a.pb0+0x84u),ld32(a.pb1+0x84u));
}
static bool live_voice_write(PPCContext *c,PPCFunc lock,PPCFunc commit,u32 state,u32 shape,u32 need){
    c->r[3]=state;c->r[4]=shape+0x358u;c->r[5]=shape+0x35cu;lock(c);
    const u32 data=ld32(shape+0x358u),avail=ld32(shape+0x35cu),
              base=ld32(state+0x84u),at=ld32(state+0x98u),capacity=ld32(state+0x8cu);
    if(c->r[3]!=1u||!base||at>capacity||avail>capacity-at||
       (data&1u)||!pcm_ram(base,capacity)||data!=base+at||!pcm_ram(data,need<=avail?need:0u))
        nx_fail(c,0,"live MusyX original lock invalid rc=%u buffer=%08X contiguous=%u",c->r[3],data,avail);
    if(avail<need)return false;
    u8 *const dst=ppc_ram_span(data,need,1);
    const u32 offset=(u32)bink_bytes;
    for(u32 i=0;i<need;i+=4u){
        const bool negative=((i+offset)&0x400u)!=0;
        const u16 a=(u16)(negative?-LIVE_LEFT:LIVE_LEFT);
        const u16 b=(u16)(negative?LIVE_RIGHT:-LIVE_RIGHT);
        dst[i]=(u8)(a>>8u);dst[i+1u]=(u8)a;dst[i+2u]=(u8)(b>>8u);dst[i+3u]=(u8)b;
    }
    c->r[3]=state;c->r[4]=need;commit(c);
    if(c->r[3]!=1u)
        nx_fail(c,0,"live MusyX original commit rejected bytes=%u",need);
    return true;
}
static _Noreturn void live_voice_fixture(PPCContext *c){
    const u32 sp=c->r[1],lr=c->lr;
    if(sched_current_ctx()!=c||g_in_irq||lr!=0x8030a0d8u||!pcm_ram(sp,0x1c8u)||
       ld32(sp+0x1c4u)!=0x8014b804u||c->r[13]!=0x804babe0u)
        nx_fail(c,0,"live MusyX fixture requires game-owner Bink context LR=%08X SP=%08X SDA=%08X",lr,sp,c->r[13]);
    const u32 parent=ld32(sp);
    if(!pcm_ram(parent,0x18u)||parent!=sp+0x1c0u||ld32(parent+0x14u)!=0x8014c2c8u||
       ld32(0x804b9d20u)||ld32(0x803e5e28u)!=0x8036819cu||ld32(0x803e5e2cu)!=0x8036805cu)
        nx_fail(c,0,"live MusyX fixture requires idle original Loading2 owner and installed backend");
    const PPCFunc installed=ppc_lookup(0x80362310u),alloc=ppc_lookup(0x8028fa88u),
                  backend=ppc_lookup(0x8036805cu),lock=ppc_lookup(0x80367da8u),
                  commit=ppc_lookup(0x80367de0u),gain=ppc_lookup(0x8036bd70u),
                  master=ppc_lookup(0x80322120u);
    if(!installed||!alloc||!backend||!lock||!commit||!gain||!master||!nx_mmio_live_ai_fixture_ready())
        nx_fail(c,0,"live MusyX fixture requires original sound functions and live AI DMA");
    installed(c);
    if(!c->r[3])nx_fail(c,0,"original sndIsInstalled returned false");
    const u64 hz=nx_ticks_hz();
    if(hz<1000u||hz>1000000000u)nx_fail(c,0,"live MusyX fixture timer invalid");
    start(PCM_WITNESS_LIVE_VOICE);
    live_aram_signature=0;
    live_voice_poll(c,hz/20u);
    const u64 baseline=ai_reads;
    if(!baseline||ai_nz||ai_seen_nonzero)
        nx_fail(c,0,"live MusyX fixture expected running silent pre-stream AI reads=%llu nonzero=%llu",
                (unsigned long long)baseline,(unsigned long long)ai_nz);
    const u32 state=live_voice_alloc(c,alloc,0x178u),shape=live_voice_alloc(c,alloc,0x360u);
    if(overlap(state&0x01ffffffu,0x178u,shape&0x01ffffffu,(shape&0x01ffffffu)+0x360u))
        nx_fail(c,0,"live MusyX fixture allocator overlap");
    st32(shape+0x08u,211u);st32(shape+0x14u,2997u);st32(shape+0x18u,100u);
    st32(shape+0x2f8u,1u);st32(shape+0x300u,state);
    st32(shape+0x25cu,shape+0x350u);st32(shape+0x268u,shape+0x354u);
    c->r[3]=state;c->r[4]=32025u;c->r[5]=16u;c->r[6]=2u;c->r[7]=0;c->r[8]=shape;
    backend(c);
    const u32 voice=ld32(state+0x80u),threshold=ld32(state+0xa4u);
    if(!c->r[3]||ld32(state+4u)!=0x80367da8u||ld32(state+8u)!=0x80367de0u||
       voice==0xffffffffu||ld32(state+0x6cu)!=32025u||ld32(state+0x70u)!=16u||
       ld32(state+0x74u)!=2u||ld32(state+0x78u)!=127u||!threshold||threshold>LIVE_VOICE_BYTES)
        nx_fail(c,0,"live MusyX original backend failed rc=%u voice=%08X start_threshold=%u",c->r[3],voice,threshold);
    /* Exact original target arithmetic (8030A2F8..8030A364) and
     * per-update clamp (8030A648..8030A694). The cadence is VUG's nominal
     * frame cadence, not a claim that the original wall intervals match. */
    if(c->r[2]!=0x804c2420u||ld32(c->r[2]-0x4a24u)!=0x3f800000u||
       ld32(c->r[2]-0x558u)!=0||ld32(c->r[2]-0x554u)!=0x3f800000u||
       ld32(c->r[2]-0x54cu)!=0x3f4ccccdu||ld32(c->r[2]-0x550u)!=0x47000000u)
        nx_fail(c,0,"unexpected original movie gain constants");
    master(c);
    const double m=c->f[1].ps0;
    if(!(m>=0.0&&m<=1.0))
        nx_fail(c,0,"live movie master gain not in original slider range");
    const unsigned target=(u32)d2u(fctiwz(rsingle(32768.0*rsingle((double)0.8f*rsingle(1.0*m)))));
    if(target<10u||target>26214u)
        nx_fail(c,0,"live movie master gain produces no audible fade target=%u",target);
    nx_log("[musyx-fixture-start] original snd installed; owner=8014C2C8 backend=8036805C voice=%08X format=32025/16/2 baseline_AI=%llu state=%08X threshold=%u target=%u delta=%u",
           voice,(unsigned long long)baseline,state,threshold,target,target/10u);
    c->r[3]=shape;c->r[4]=0;c->r[5]=0;gain(c);
    live_voice_row(c,state,0,0);
    if(ld32(state+0x78u)!=0)
        nx_fail(c,0,"original initial Bink gain request must actually set zero");
    bink_stream=state;
    if(!live_voice_write(c,lock,commit,state,shape,LIVE_VOICE_BYTES)||
       ld32(state+0xa4u)!=0||bink_jobs!=1u||bink_bytes!=LIVE_VOICE_BYTES||
       bink_nz!=1u||bink_invalid||bink_peak!=LIVE_LEFT)
        nx_fail(c,0,"live MusyX original prefill/activate failed threshold=%u jobs=%llu peak=%u",
                ld32(state+0xa4u),(unsigned long long)bink_jobs,bink_peak);
    const u64 t0=nx_monotonic_ticks();
    live_voice_row(c,state,11,0); /* activation after the original zero-gain prefill */
    unsigned previous=0,requested=0,step=0;
    bool deadline_seen=false,refill1=false,refill2=false,refill3=false;
    const u64 early=hz*74165u/1000000u;
    do{
        sched_poll(c);
        const u64 elapsed=nx_monotonic_ticks()-t0;
        if(live_voice_stops)break; /* preserve the first real transition */
        if(elapsed>=early){
            const u32 available=ld32(state+0xb8u),rd=ld32(state+0x9cu),wr=ld32(state+0x98u);
            const bool exact=available==4604u&&rd==1916u&&wr==99840u;
            if(!deadline_seen){
                deadline_seen=true;
                nx_log("[musyx-refill-deadline] elapsed_us=%llu ready=%u read=%u write=%u free=%u",
                    (unsigned long long)(elapsed*1000000u/hz),exact,rd,wr,available);
            }
            if(!refill1&&exact){
                live_voice_row(c,state,13,requested);
                refill1=live_voice_write(c,lock,commit,state,shape,2688u);
                refill2=refill1&&ld32(state+0xb8u)==1916u&&ld32(state+0x98u)==0u&&
                    live_voice_write(c,lock,commit,state,shape,1152u);
                if(!refill2)nx_fail(c,0,"original lock did not reproduce exact natural VUG paired wrap");
                nx_log("[musyx-refill-pair] exact known VUG ring state, actual elapsed_us=%llu",
                       (unsigned long long)(elapsed*1000000u/hz));
            }
            if(refill2&&!refill3&&ld32(state+0xb8u)>=3840u){
                refill3=live_voice_write(c,lock,commit,state,shape,3840u);
                if(refill3)live_voice_row(c,state,14,requested);
            }
        }
        while(step<10u&&elapsed>=(u64)(step+1u)*hz*100u/2997u&&!live_voice_stops){
            ++step;requested+=target/10u;
            if(requested>target)requested=target;
            c->r[3]=shape;c->r[4]=0;c->r[5]=requested;gain(c);
            const unsigned actual=ld32(state+0x78u);
            live_voice_row(c,state,step,requested);
            if(actual<previous||actual>127u)
                nx_fail(c,0,"original gain conversion not monotonic step=%u gain=%u last=%u",step,actual,previous);
            previous=actual;
        }
        if(live_voice_stops||elapsed>=hz*2u)break;
        nx_idle_wait(1);
    }while(true);
    if(!previous&&!live_voice_stops)nx_fail(c,0,"original ten-step gain never left zero");
    live_voice_row(c,state,12,requested);
    const unsigned e=__atomic_exchange_n(&nx_movie_pcm_epoch,0,__ATOMIC_ACQ_REL);
    drain(e,tb_now());report("live-synthetic");
    nx_log("[musyx-fixture-result] refill=%u/%u/%u voice_stops=%u signature_words=%u baseline_AI=%llu final_AI=%llu nonzero_AI=%llu matched_nonzero_writer=%llu",
           refill1,refill2,refill3,live_voice_stops,
           live_aram_signature,(unsigned long long)baseline,(unsigned long long)ai_reads,
           (unsigned long long)ai_nz,(unsigned long long)ai_seen_nonzero);
    if(live_voice_stops)nx_fail(c,0,"observed real original DSP voice deactivation: see [pcm-stream-stop]");
    if(!refill3)nx_fail(c,0,"synthetic did not reproduce exact VUG ring-ready sequence; no forced writes");
    if(!live_aram_signature||ai_reads<=baseline||!ai_nz||!ai_seen_nonzero||
       __atomic_load_n(&full,__ATOMIC_RELAXED))
        nx_fail(c,0,"live MusyX synthetic original callback path did not reach nonzero DSP->AI; see numeric witness");
    nx_guest_exit(c,0,"live MusyX synthetic voice through original zero/ten-step fade, lock/commit, ARAM, DSP and AI; no original movie audio tested");
}

void nx_movie_pcm_open(PPCContext *c,const char *path){
    if(allow_live_voice&&!strcmp(path,"movies/gc_Loading2.bik"))live_voice_fixture(c);
    if(mode==PCM_WITNESS_VUG){
        const unsigned e=__atomic_exchange_n(&nx_movie_pcm_epoch,0,__ATOMIC_ACQ_REL);
        drain(e,tb_now());report("VUG-end");
        mode=0;
        if(ai_reads>=100u&&!ai_nz)
            nx_fail(c,0,"VUG original PCM silent at AI; see [pcm-bink-path] and [pcm-path]");
    }
    if(strcmp(path,"movies/GC_VUG_Logo.bik"))return;
    /* Open the isolated read-only flag only at the real VUG call. Nothing
     * added to Loading2 scheduling, IO tracing, or movie/level selection. */
    FILE *f=fopen(NX_APP "/qa-movie-pcm.enabled","rb");
    if(!f)return;
    char tag[64]={0};
    const bool read=fgets(tag,sizeof tag,f)!=NULL;
    fclose(f);tag[strcspn(tag,"\r\n")]=0;
    if(!read||strcmp(tag,"Metalcomp-NX VUG PCM v2"))
        nx_fail(c,0,"invalid explicit VUG PCM marker");
    const u32 sp=c->r[1];
    if(c->lr!=0x8030a0d8u||!pcm_ram(sp,0x1c8u)||ld32(sp+0x1c4u)!=0x8014b804u)
        nx_fail(c,0,"VUG PCM requires the original Bink player context");
    const u32 parent=ld32(sp);
    if(!pcm_ram(parent,0x18u)||parent!=sp+0x1c0u||ld32(parent+0x14u)!=0x801581a8u)
        nx_fail(c,0,"VUG PCM requires the original 80157F3C transition");
    start(PCM_WITNESS_VUG);
    open_pending=true;bink_flags=c->r[4];
    nx_log("[pcm-path-start] VUG original movie owner=801581A8 BinkOpen_flags=%08X factory=%08X backend=%08X",
        bink_flags,ld32(0x803e5e28u),ld32(0x803e5e2cu));
}
void nx_movie_pcm_opened(PPCContext *c){
    if(!open_pending)return;
    open_pending=false;
    const u32 movie=c->r[3];
    if(!movie||!pcm_ram(movie,0x304u))nx_fail(c,0,"VUG original BinkOpen failed");
    const u32 tracks=ld32(movie+0xf0u),active=ld32(movie+0x2f8u),state=ld32(movie+0x300u);
    if(!tracks||!active||!state||!pcm_ram(state,0xbcu)){
        nx_log("[pcm-bink-open] movie=%08X tracks=%u active=%u state=%08X flags=%08X backend=%08X",
            movie,tracks,active,state,ld32(movie+0x20u),ld32(0x803e5e2cu));
        nx_fail(c,0,"original VUG opened no MusyX audio track");
    }
    const u32 voice=ld32(state+0x80u),commit=ld32(state+8u);
    nx_log("[pcm-bink-open] movie=%08X tracks=%u active=%u state=%08X voice=%08X commit=%08X rate=%u bits=%u channels=%u volume=%u flags=%08X",
        movie,tracks,active,state,voice,commit,ld32(state+0x6cu),ld32(state+0x70u),ld32(state+0x74u),
        ld32(state+0x78u),ld32(movie+0x20u));
    if(voice==0xffffffffu||commit!=0x80367de0u)
        nx_fail(c,0,"VUG original backend did not allocate the expected MusyX stream");
    bink_stream=state;
}
void nx_movie_pcm_fixture_begin(u32 off,u32 n){
    start(PCM_WITNESS_FIXTURE);watch(off,n);
    fixture_written=fixture_lo=off;fixture_hi=off+n;
}
void nx_movie_pcm_fixture_producer(u32 off,u32 n){
    if(mode!=PCM_WITNESS_FIXTURE||off<0x200u||!pcm_ram(off,n)||n<16u)
        nx_fail(NULL,0,"invalid synthetic Bink PCM producer fixture");
    const u8 center[]={0x80,0x80,0x02,0xff,0x80};
    if(pcm_peak(center,2u,8u)||pcm_peak(center+2,3u,8u)!=32512u)
        nx_fail(NULL,0,"8-bit Bink PCM neutral/range observation changed");
    bink_stream=0x80000000u+off-0x200u;
    st32(bink_stream+0x70u,16u);st32(bink_stream+0x80u,0x01234567u);
    st32(bink_stream+0x84u,0x80000000u+off);st32(bink_stream+0x8cu,n);
    st32(bink_stream+0x98u,0);st32(bink_stream+0xb8u,n);
    nx_movie_pcm_bink(bink_stream,n);
    if(bink_jobs!=1u||bink_bytes!=n||bink_nz!=1u||bink_peak!=32767u||bink_invalid)
        nx_fail(NULL,0,"16-bit Bink PCM commit observation fixture mismatch");
    nx_log("[pcm-bink-producer-pass] synthetic original callback layout + pre-commit span; 8/16-bit peak exact");
}
void nx_movie_pcm_fixture_end(unsigned transfers,unsigned pushes){
    const unsigned e=__atomic_exchange_n(&nx_movie_pcm_epoch,0,__ATOMIC_ACQ_REL);
    drain(e,tb_now());report("fixture");
    mode=0;
    if(writes_total!=transfers||writes_match!=transfers||writes_nz!=transfers||
        !pushes||ai_reads!=pushes||ai_nz!=pushes||ai_seen_nonzero!=pushes||
        fixture_written!=fixture_hi||peak!=32767u||
        __atomic_load_n(&full,__ATOMIC_RELAXED))
        nx_fail(NULL,0,"numeric PCM fixture mismatch at DSP->MEM1->AI handoff");
    nx_log("[pcm-path-pass] %u actual DSP IFX copies -> exact MEM1/AI synthetic span",transfers);
}
