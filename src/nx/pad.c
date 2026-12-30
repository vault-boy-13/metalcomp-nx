/* Native libnx controller sample adapter for the HLE ABI in Route D. */
#include "nx.h"
#include "qa_pad_ring.h"

static u32 sampling_callback;
static bool initialized;

void hle_PADInit(PPCContext *c){
    NXPadSample sample=nx_pad_snapshot();
    initialized=true;
    nx_log("PADInit native HID port0 connected=%u; other ports disconnected",sample.connected);
    RET(1);
}
void hle_PADReset(PPCContext *c){
    if(!initialized)nx_fail(c,0,"PADReset before PADInit");
    (void)nx_pad_snapshot();RET(1);
}
void hle_PADRecalibrate(PPCContext *c){
    /* Native HID reports calibrated stick centers. Refresh that sample. */
    if(!initialized)nx_fail(c,0,"PADRecalibrate before PADInit");
    (void)nx_pad_snapshot(); RET(1);
}
void hle_PADControlMotor(PPCContext *c){
    /* The pinned US DOL body at 80341884 is PADControlAllMotors, not the
     * channel/command ABI of the donor's symbol label. It iterates over four
     * u32 commands; our port's SI/PAD capability explicitly has no motors. */
    const u32 commands=ARG(0);
    ppc_ram_span(commands,16,0);
    static bool noted;
    if(!noted){noted=true;nx_log("PADControlAllMotors EA=%08X, no rumble-capable channels",commands);}
}
void hle_PADSetSamplingCallback(PPCContext *c){
    u32 old=sampling_callback,next=ARG(0);
    if(next&&!ppc_lookup(next))nx_fail(c,next,"unresolved PAD sampling callback");
    sampling_callback=next;RET(old);
}
void pad_retrace(PPCContext *c){
    if(sampling_callback)guest_callback(c,sampling_callback,0,0,0);
}
/* These are witnesses in the original game sampler/consumer, not a second
 * game input path. With no explicit marker, SDK PADRead is unchanged. */
enum { PAD0_RAW=0x80436b68u, PAD_SAMPLE_LR=0x802c0468u,
       PAD_SDA=0x804babe0u, PAD_ARRAY=0x804b9888u, PAD_COUNT=0x804b988cu,
       PAD_CAP=0x804b9898u, PAD_ACTIONS=0x80435878u };
typedef struct { u32 base,index,vi; bool valid,release; } QaRecord;
static NxQaPulse qa_pulse;
static QaRecord qa_staged,qa_press,qa_release;
static NXPadSample qa_sample;
static bool qa_checked,qa_enabled;
static u32 qa_checked_vi,qa_sequence;
static unsigned qa_saturated;
unsigned nx_qa_pad_epoch;

static bool qa_ram(u32 ea,u32 n){
    return ea>=0x80000000u&&ea<0x80000000u+MEM_SIZE&&n<=0x80000000u+MEM_SIZE-ea;
}
static void qa_failed(const char *reason,u32 vi,u32 idx,u32 cap){
    nx_log("[qa-pad-failed] seq=%u reason=%s VI=%u phase=%u slot=%u/%u press=%u neutral=%u",
           qa_sequence,reason,vi,qa_pulse.phase,idx,cap,qa_press.vi,qa_release.vi);
    qa_pulse.phase=NXQP_IDLE;qa_staged.valid=false;nx_qa_pad_epoch=0;
}
static void qa_apply(PPCContext *c,u32 dst,NXPadSample *in){
    if(c->lr!=PAD_SAMPLE_LR||dst!=PAD0_RAW||c->r[13]!=PAD_SDA||!in->connected)return;
    if(!qa_checked){
        qa_checked=true;
        char line[64]={0};
        FILE *f=fopen(NX_APP "/qa-pad.enabled","rb");
        if(f){qa_enabled=fgets(line,sizeof line,f)&&!strncmp(line,"Metalcomp-NX QA v1",18);fclose(f);}
        if(qa_enabled)nx_stage("qa-pad","Explicit local controller fixture; fresh original sampling batch required");
    }
    if(!qa_enabled)return;
    const u32 vi=g_retrace_count,idx=ld32(PAD_COUNT),cap=ld32(PAD_CAP);
    if(qa_pulse.phase==NXQP_IDLE && (!qa_checked_vi||vi-qa_checked_vi>=12u)){
        qa_checked_vi=vi?vi:1;
        FILE *f=fopen(NX_APP "/qa-pad.txt","rb");
        if(f){
            unsigned id,duration,buttons,tl,tr;
            int sx,sy,cx,cy;
            char tail,line[128];
            if(fgets(line,sizeof line,f)&&
               sscanf(line,"%u %u %x %d %d %d %d %u %u %c",&id,&duration,&buttons,&sx,&sy,&cx,&cy,&tl,&tr,&tail)==9 &&
               id>qa_sequence&&duration&&duration<=900u&&!(buttons&~0x1f7fu)&&sx>=-100&&sx<=100&&
               sy>=-100&&sy<=100&&cx>=-100&&cx<=100&&cy>=-100&&cy<=100&&tl<=255&&tr<=255){
                qa_sample=(NXPadSample){.connected=true,.buttons=(u16)buttons,.sx=(s8)sx,.sy=(s8)sy,
                    .cx=(s8)cx,.cy=(s8)cy,.tl=(u8)tl,.tr=(u8)tr};
                qa_pulse=(NxQaPulse){.phase=NXQP_WAIT,.phase_vi=vi,.duration=duration,
                    .tap=buttons&&duration<=22u&&!sx&&!sy&&!cx&&!cy&&!tl&&!tr};
                qa_sequence=id;qa_saturated=0;
                qa_press=(QaRecord){0};qa_release=(QaRecord){0};nx_qa_pad_epoch=id;
                nx_log("[qa-pad-queued] seq=%u VI=%u slot=%u/%u mask=%04X",id,vi,idx,cap,buttons);
            }
            fclose(f);
        }
    }
    if(qa_pulse.phase==NXQP_IDLE)return;
    if(cap<2u||cap>13u||idx>=cap)
        nx_fail(c,0,"original QA pad capacity/index outside audited range: %u/%u",idx,cap);
    if(qa_pulse.phase==NXQP_WAIT&&idx==cap-1u)++qa_saturated;
    const NxQaTimeout expired=nx_qa_expired(&qa_pulse,vi);
    if(expired!=NXQP_ACTIVE){
        static const char *const reason[]={"none","fresh-press","press-consumer","fresh-neutral","neutral-consumer"};
        qa_failed(reason[expired],vi,idx,cap);return; /* real PAD unchanged */
    }
    const NxQaPhase prior=qa_pulse.phase;
    const NxQaResult result=nx_qa_gate(&qa_pulse,vi,idx,cap);
    if(result==NXQP_UNCHANGED)return;
    if(prior==NXQP_WAIT||(prior!=NXQP_RELEASING&&qa_pulse.phase==NXQP_RELEASING)){
        const u32 list=ld32(PAD_ARRAY);
        if(!qa_ram(list,16u))nx_fail(c,0,"invalid original PAD ring pointer array");
        const u32 base=ld32(list);
        if(idx!=0u||!qa_ram(base,cap*80u))nx_fail(c,0,"invalid original PAD ring record");
        qa_staged=(QaRecord){base,idx,vi,true,result==NXQP_NEUTRAL};
    }
    *in=result==NXQP_PRESS?qa_sample:(NXPadSample){.connected=true};
}

void hle_Pad_SampleCallback(PPCContext *c){
    f_802C0438_orig(c);
    if(!qa_staged.valid)return;
    const QaRecord r=qa_staged;
    qa_staged.valid=false;
    const u16 raw=(u16)ld16(PAD0_RAW),want=r.release?0u:qa_sample.buttons;
    if(ld32(PAD_COUNT)!=r.index+1u||raw!=want||ld32(r.base+r.index*80u)!=1u)
        nx_fail(c,0,"original PAD sampler did not commit QA record seq=%u expected=%04X raw=%04X",qa_sequence,want,raw);
    const u32 st=r.base+r.index*80u;
    if(ld32(st+0x30u)!=(want&0x0100u?0x3f800000u:0u)||
       ld32(st+0x08u)!=(want&0x1000u?0x3f800000u:0u))
        nx_fail(c,0,"original QA A/Start analog-button field mismatch seq=%u",qa_sequence);
    if(r.release){
        qa_release=r;
        nx_log("[qa-pad-neutral-written] seq=%u VI=%u slot=%u",qa_sequence,r.vi,r.index);
        return;
    }
    qa_press=r;
    nx_log("QA PAD seq=%u VI=%u..%u mask=%04X sticks=%d,%d;%d,%d trigger=%u,%u fresh=1 saturated=%u",
           qa_sequence,r.vi,r.vi+qa_pulse.duration,want,qa_sample.sx,qa_sample.sy,
           qa_sample.cx,qa_sample.cy,qa_sample.tl,qa_sample.tr,qa_saturated);
}

void nx_qa_pad_consumed(PPCContext *c,u32 count,u32 list){
    (void)c;
    if(!nx_qa_pad_epoch||!count||!qa_ram(list,16u))return;
    const u32 base=ld32(list);
    const QaRecord *const r=qa_pulse.consumed?&qa_release:&qa_press;
    if(!r->valid||base!=r->base||r->index>=count)return;
    const u32 a=ld32(PAD_ACTIONS+11u*12u),start=ld32(PAD_ACTIONS+1u*12u);
    nx_log("[qa-pad-consumed] seq=%u VI=%u count=%u slot=%u release=%u raw=%04X A=%02X Start=%02X axisY=%08X",
           qa_sequence,g_retrace_count,count,r->index,r->release,r->release?0u:qa_sample.buttons,
           a,start,ld32(PAD_ACTIONS+3u*12u+4u));
    if(r->release){
        if(((qa_sample.buttons&0x0100u)&&(a&1u))||((qa_sample.buttons&0x1000u)&&(start&1u))){
            qa_failed("decoded-digital-neutral",g_retrace_count,r->index,count);return;
        }
        qa_pulse.phase=NXQP_IDLE;nx_qa_pad_epoch=0;
        nx_log("QA PAD released seq=%u VI=%u",qa_sequence,g_retrace_count);
    }else{
        const u32 mask=qa_pulse.tap?3u:1u;
        if(((qa_sample.buttons&0x0100u)&&(a&mask)!=mask)||((qa_sample.buttons&0x1000u)&&(start&mask)!=mask)){
            qa_failed("decoded-digital-press",g_retrace_count,r->index,count);return;
        }
        nx_qa_press_observed(&qa_pulse,g_retrace_count);
    }
}

void hle_PADRead(PPCContext *c){
    if(!initialized)nx_fail(c,0,"PADRead before PADInit");
    u32 dst=ARG(0);
    memset(ppc_ram_span(dst,48,1),0,48);
    NXPadSample sample=nx_pad_snapshot();
    qa_apply(c,dst,&sample);
    for(unsigned ch=0;ch<4;ch++,dst+=12){
        if(ch||!sample.connected){st8(dst+10,(u8)-1);continue;}
        st16(dst,sample.buttons);
        st8(dst+2,(u8)sample.sx);st8(dst+3,(u8)sample.sy);
        st8(dst+4,(u8)sample.cx);st8(dst+5,(u8)sample.cy);
        st8(dst+6,sample.tl);st8(dst+7,sample.tr);
    }
    RET(0); /* no rumble-capable channel declared by this adapter */
}
