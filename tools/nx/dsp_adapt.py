"""Pin and adapt Route D's licensed DSP core to separate CPU and native device owners.
The two approved Dolphin ROM/coef files are free implementations, not console firmware.
Their exact bytes are converted to words only in the ignored local build slot.
"""
from pathlib import Path
import re, struct

from nx.adapt import replace, bounded, update

DSP_FILES = ("d/runtime/dsp/dsp.h", "d/runtime/dsp/dsp.c",
             "dolphin/dsp/dsp_rom.bin", "dolphin/dsp/dsp_coef.bin")

def prepare_dsp(work, inputs):
    out = work/"runtime/dsp"
    header=inputs[DSP_FILES[0]].read_text(encoding="utf-8")
    header=header.replace("int dsp_init(const char *rom_dir, u8 *aram, u32 aram_size);",
                          "int dsp_init(u8 *aram, u32 aram_size);\nvoid nx_dsp_pump(void);\nvoid nx_dsp_cleanup(void);")
    update(out/"dsp.h",header)
    lines = []
    for name,p in (("nx_free_irom",inputs[DSP_FILES[2]]),("nx_free_coef",inputs[DSP_FILES[3]])):
        raw=p.read_bytes()
        words=struct.unpack(">"+str(len(raw)//2)+"H",raw)
        lines.append("static const u16 "+name+"["+str(len(words))+"] = {")
        for i in range(0,len(words),16):
            lines.append("    "+", ".join(f"0x{x:04X}" for x in words[i:i+16])+",")
        lines.append("};")
    update(out/"licensed_rom.inc","\n".join(lines)+"\n")
    src=inputs[DSP_FILES[1]].read_text(encoding="utf-8")
    src=bounded(src,"#define WIN32_LEAN_AND_MEAN","/* ---- estado",r"""
#include "nx.h"
#include "dsp.h"
#include "licensed_rom.inc"
#include "dsp_mailbox.h"
#include <limits.h>
#ifndef METALCOMP_HOST_TEST
#include <switch.h>
#endif

/* DIRQ signal remains a one-bit atomic handoff, consumed by the guest CPU. */
static s32 nx_exchange(volatile s32 *p, s32 v) { return __atomic_exchange_n(p,v,__ATOMIC_ACQ_REL); }
#ifndef METALCOMP_HOST_TEST
static Thread dsp_worker;
static Mutex dsp_mutex;
static bool dsp_worker_up;
static volatile bool dsp_worker_stop;
static volatile unsigned dsp_fault;
static u32 dsp_fault_a, dsp_fault_b;
static void dsp_enter(void){mutexLock(&dsp_mutex);}
static void dsp_leave(void){mutexUnlock(&dsp_mutex);}
#else
static void dsp_enter(void){}
static void dsp_leave(void){}
#endif
static void dsp_bad(unsigned reason,u32 a,u32 b);


""")
    src=re.sub(r"\bLONG\b","s32",src).replace("InterlockedExchange","nx_exchange").replace("InterlockedAnd","nx_and")
    src=bounded(src,"    if (len > 0x4000)", "    if (ctl & 1)",r"""
    if ((len & 1u) || len > 0x2000u - (dsp_addr & 0x1FFFu))
        {dsp_bad(1,dsp_addr,len);return;}
    u16 *mem = (ctl & 2) ? iram : dram;
    u16 *p = mem + (dsp_addr / 2 & 0xFFF);
    u32 off=(addr&0x7FFFFFFFu)&~((addr>>1)&0x40000000u);
    if(off>=MEM_SIZE||len>MEM_SIZE-off){dsp_bad(2,addr,len);return;}
    u8 *m=g_mem+off;
""")
    src=replace(src,"        if (!(ctl & 2))\n            for (u32 i = 0; i < len / 2u; i++) { m[2 * i] = (u8)(p[i] >> 8); m[2 * i + 1] = (u8)p[i]; }",r'''
        if (!(ctl & 2)){
            for (u32 i = 0; i < len / 2u; i++) { m[2 * i] = (u8)(p[i] >> 8); m[2 * i + 1] = (u8)p[i]; }
#ifndef METALCOMP_HOST_TEST
            if(nx_movie_pcm_active())nx_movie_pcm_dsp_write(off,m,len);
#endif
        }''')
    src=replace(src,"static void op_nop(u16 o) { (void)o; }",
                "static void op_nop(u16 o) { (void)o; }\n"
                "static void nx_bad_op(u16 o) { dsp_bad(3,(u16)(pc-1),o); }")
    src=replace(src,"        op_table[i] = op_nop;","        op_table[i] = nx_bad_op;")
    src=replace(src,"        ext_table[i] = ext_nop;","        ext_table[i] = nx_bad_op;")
    src=replace(src,"static volatile s32 mailbox[2];","static u32 mailbox[2];")
    src=replace(src,"static u16 pc, control_reg;","static u16 pc, control_reg;")
    src=bounded(src,"static void mail_write_hi(", "static void do_dma",r"""
static void mail_write_hi(int mb,u16 v) { nx_dsp_mb_write(&mailbox[mb],v,true); }
static void mail_write_lo(int mb,u16 v) { nx_dsp_mb_write(&mailbox[mb],v,false); }
static u16 mail_read_hi(int mb) { return nx_dsp_mb_hi(&mailbox[mb]); }
static u16 mail_read_lo(int mb) { return nx_dsp_mb_lo(&mailbox[mb]); }

""")
    src=replace(src,"u16 dsp_cpu_read_mail_hi(int cpu_mb) { return mail_read_hi(cpu_mb ? 0 : 1); }",r"""
u16 dsp_cpu_read_mail_hi(int cpu_mb) {
    nx_dsp_pump();
    const u16 v=mail_read_hi(cpu_mb?0:1);
#ifndef METALCOMP_HOST_TEST
    if(nx_lp_event_active){++nx_lp_dsp[0];if(!(v&0x8000u))++nx_lp_dsp[1];}
#endif
    return v;
}""")
    src=replace(src,"u16 dsp_cpu_read_mail_lo(int cpu_mb) { return","u16 dsp_cpu_read_mail_lo(int cpu_mb) { nx_dsp_pump(); return")
    src=replace(src,"void dsp_cpu_write_mail_hi(u16 v) { mail_write_hi(0, v); }","void dsp_cpu_write_mail_hi(u16 v) { nx_dsp_pump(); mail_write_hi(0,v); }")
    src=replace(src,"void dsp_cpu_write_mail_lo(u16 v) { mail_write_lo(0, v); }","void dsp_cpu_write_mail_lo(u16 v) { nx_dsp_pump(); mail_write_lo(0,v); }")
    src=bounded(src,"/* A CPU não toca no estado do DSP", "static void apply_control",r"""
static u64 init_code_set_at, dsp_epoch;
static bool dsp_ready;
static void apply_control(u16 val);

u16 dsp_cpu_read_control(void) {
    nx_dsp_pump();
    return __atomic_load_n(&control_reg,__ATOMIC_ACQUIRE)&NX_DSP_CR_MASK;
}
u16 dsp_cpu_write_control(u16 val) {
    nx_dsp_pump();
    const u16 old=__atomic_load_n(&control_reg,__ATOMIC_ACQUIRE);
    if(nx_dsp_cr_same_write(&control_reg,old,val)){
#ifndef METALCOMP_HOST_TEST
        if(nx_lp_event_active)++nx_lp_dsp[2];
#endif
        return val&NX_DSP_CR_MASK;
    }
#ifndef METALCOMP_HOST_TEST
    const u64 lp=nx_lp_ev_begin();
    if(nx_lp_event_active)++nx_lp_dsp[3];
#endif
    dsp_enter();
#ifndef METALCOMP_HOST_TEST
    if(lp)nx_lp_end(NXLP_EV_DSP_LOCK,lp);
#endif
    apply_control(val);
    const u16 v=__atomic_load_n(&control_reg,__ATOMIC_ACQUIRE)&NX_DSP_CR_MASK;
    dsp_leave();
    return v;
}

""")
    src=replace(src,"u8 *m = g_mem + (0x01000000 & MEM_MASK);",
                "u8 *m = ppc_ram_span(0x81000000u, 0x1000u, 0);")
    a=src.index("static void drain_control_queue(void)")
    src=src[:a]+r"""
/* The guest PPC CPU is still static AOT. The separate audio DSP retains D's
 * real instruction implementation on a dedicated native worker. Stateful
 * control changes still serialize with that worker at the same boundaries. */
static void dsp_bad(unsigned reason,u32 a,u32 b){
#ifdef METALCOMP_HOST_TEST
    nx_fail(NULL,0,"DSP fault %u a=%08X b=%08X",reason,a,b);
#else
    dsp_fault_a=a;dsp_fault_b=b;control_reg|=CR_HALT;
    __atomic_store_n(&dsp_fault,reason,__ATOMIC_RELEASE);
#endif
}
#ifndef METALCOMP_HOST_TEST
enum { DSP_QUANTUM=2048, DSP_ACTIVE_QUANTA=8, DSP_CADENCE_MS=350 };
typedef struct {
    bool active;
    unsigned generation,limit,observed_core;
    u64 start,end,hz,steps,clipped,halted,yields,yield_ticks;
} NxDspCadence;
/* Read/written under the same owner mutex as the DSP machine. */
static NxDspCadence cadence;
static bool voice_pc_active;
static u32 voice_pc_seed,voice_pc_samples[0x2001u];
static unsigned dsp_pc_bin(u16 addr){
    if(addr<0x1000u)return addr;
    if(addr>=0x8000u&&addr<0x9000u)return 0x1000u+addr-0x8000u;
    return 0x2000u;
}
void nx_dsp_voice_pc_begin(void){
    dsp_enter();
    memset(voice_pc_samples,0,sizeof voice_pc_samples);
    voice_pc_seed=1;voice_pc_active=true;
    dsp_leave();
}
void nx_dsp_voice_pc_end(void){
    dsp_enter();voice_pc_active=false;
    u32 count[8]={0};unsigned addr[8]={0};u64 total=0;
    for(unsigned i=0;i<0x2001u;++i){
        const u32 n=voice_pc_samples[i];total+=n;
        for(unsigned j=0;j<8u;++j)if(n>count[j]){
            for(unsigned k=7u;k>j;--k){count[k]=count[k-1u];addr[k]=addr[k-1u];}
            count[j]=n;addr[j]=i;break;
        }
    }
    dsp_leave();
    for(unsigned i=0;i<8u&&count[i];++i){
        const unsigned ea=addr[i]<0x1000u?addr[i]:addr[i]<0x2000u?0x8000u+addr[i]-0x1000u:0xffffffffu;
        nx_log("[dsp-voice-hot] rank=%u PC=%04X hits=%u samples=%llu",i+1u,ea,count[i],(unsigned long long)total);
    }
}
#endif
static inline void dsp_execute_budget(u64 budget){
    while(budget--&&!(control_reg&CR_HALT)){step();g_dsp_cycles++;}
}
static void run_dsp(u64 target,u64 max_steps){
#ifndef METALCOMP_HOST_TEST
    const bool witnessed=cadence.active||nx_movie_pcm_active();
    u64 done=0,clipped=0,halted=0;
#endif
    if (control_reg & CR_HALT){
#ifndef METALCOMP_HOST_TEST
        halted=target>g_dsp_cycles?target-g_dsp_cycles:0u;
#endif
        g_dsp_cycles=target;
    }
    else {
        u64 budget=target>g_dsp_cycles?target-g_dsp_cycles:0;
        /* Match donor clock debt policy; never invent mailbox/IRQ results. */
        if(budget>400000u){
#ifndef METALCOMP_HOST_TEST
            if(witnessed)clipped=budget-400000u;
#endif
            g_dsp_cycles=target-400000u;budget=400000u;
        }
        if(budget>max_steps)budget=max_steps;
#ifndef METALCOMP_HOST_TEST
        const u64 before=witnessed?g_dsp_cycles:0u;
#endif
#ifndef METALCOMP_HOST_TEST
        if(voice_pc_active&&budget){
            /* One deterministic pseudorandom offset per nonempty quantum;
             * no per-instruction logging and no altered instruction count. */
            voice_pc_seed=voice_pc_seed*1664525u+1013904223u;
            const u64 phase=(voice_pc_seed>>16u)%budget;
            dsp_execute_budget(phase);
            if(!(__atomic_load_n(&control_reg,__ATOMIC_RELAXED)&CR_HALT))++voice_pc_samples[dsp_pc_bin(pc)];
            dsp_execute_budget(budget-phase);
        }else
#endif
        dsp_execute_budget(budget);
#ifndef METALCOMP_HOST_TEST
        if(witnessed)done=g_dsp_cycles-before;
#endif
        if(control_reg&CR_HALT){
#ifndef METALCOMP_HOST_TEST
            halted=target>g_dsp_cycles?target-g_dsp_cycles:0u;
#endif
            g_dsp_cycles=target;
        }
    }
    if ((control_reg & CR_INIT_CODE) && g_dsp_cycles - init_code_set_at > 10000)
        control_reg &= ~CR_INIT_CODE;
#ifndef METALCOMP_HOST_TEST
    if(cadence.active){cadence.steps+=done;cadence.clipped+=clipped;cadence.halted+=halted;}
    else if(witnessed)nx_movie_pcm_dsp_time(done,clipped,halted);
#endif
}
#ifndef METALCOMP_HOST_TEST
unsigned nx_dsp_pcm_fixture_copy(u32 off,const u8 *p,u32 n){
    if(!nx_movie_pcm_active()||!dsp_ready||(n&1u)||off>=MEM_SIZE||n>MEM_SIZE-off)return 0;
    unsigned transfers=0;
    dsp_enter();
    if(!(control_reg&CR_HALT)){dsp_leave();return 0;}
    while(n){
        const unsigned k=n>0x2000u?0x2000u:n;
        for(unsigned i=0;i<k/2u;++i)dram[i]=(u16)((p[2*i]<<8)|p[2*i+1]);
        ifx[0xC9]=1u;ifx[0xCD]=0u;ifx[0xCE]=(u16)(off>>16);ifx[0xCF]=(u16)off;ifx[0xEF]=0u;
        write_ifx(0xFFCBu,(u16)k);
        n-=k;off+=k;p+=k;++transfers;
    }
    dsp_leave();
    return transfers;
}
#endif
#ifndef METALCOMP_HOST_TEST
static void dsp_thread_main(void *unused){
    (void)unused;
    u64 active_since=0,previous_yield_ticks=0;
    unsigned consecutive=0,yield_generation=0,previous_generation=0;
    while(!__atomic_load_n(&dsp_worker_stop,__ATOMIC_ACQUIRE)){
        dsp_enter();
        /* Same quantum, stop checks and serialization as the donor adapter.
         * Only throttle the extra kernel yields while the worker is in debt. */
        const bool fixture=cadence.active;
        const unsigned generation=fixture?cadence.generation:0u;
        const u64 stamp=fixture?nx_monotonic_ticks():tb_now();
        const u64 hz=fixture?cadence.hz:TB_HZ;
        if(fixture&&yield_generation==generation){
            ++cadence.yields;cadence.yield_ticks+=previous_yield_ticks;
        }
        if(generation!=previous_generation){consecutive=0;previous_generation=generation;}
        yield_generation=0;
        const bool deadline=fixture&&stamp>=cadence.end;
        const u64 target=fixture?(deadline?g_dsp_cycles:(stamp-cadence.start)*81000000u/hz)
                                :(stamp-dsp_epoch)*2u;
        if(!deadline){
            if(fixture&&cadence.observed_core==UINT_MAX)cadence.observed_core=svcGetCurrentProcessorNumber();
            run_dsp(target,DSP_QUANTUM);
        }
        const bool idle=deadline||g_dsp_cycles>=target||!!(control_reg&CR_HALT);
        /* Measured cadence variant was a no-go for sound. Only A/B asks for 8. */
        const unsigned limit=fixture?cadence.limit:1u;
        dsp_leave(); /* every 2048 DSP steps still admits/reset/IRQ/control ownership */
        if(idle){
            consecutive=0;
            svcSleepThread(1000000);
        }else{
            if(!consecutive)active_since=stamp;
            if(++consecutive>=limit||stamp-active_since>=hz/500u){
                consecutive=0;
                const u64 before=fixture?nx_monotonic_ticks():0u;
                svcSleepThread(0); /* at most 8 active quanta, or ~2-ms owner budget */
                if(fixture){yield_generation=generation;previous_yield_ticks=nx_monotonic_ticks()-before;}
            }
        }
    }
}
void nx_dsp_cadence_smoke(void){
    if(!dsp_ready||!dsp_worker_up||nx_movie_pcm_active())
        nx_fail(NULL,0,"DSP cadence fixture requires independent native worker");
    s32 core=-1,priority=-1;u64 affinity=0;
    const Handle h=dsp_worker.handle;
    const Result pr=svcGetThreadPriority(&priority,h),cp=svcGetThreadCoreMask(&core,&affinity,h);
    const u64 hz=nx_ticks_hz(),ns=DSP_CADENCE_MS*1000000ull;
    if(!hz||hz>1000000000ull)nx_fail(NULL,0,"invalid DSP cadence host timer");
    const u64 span=hz*ns/1000000000ull;
    u64 retired[2]={0},clipped[2]={0},yields[2]={0},kernel_us[2]={0};
    for(unsigned lane=0;lane<4u;++lane){
        const bool batch=lane==1u||lane==2u;
        dsp_enter();
        const u16 control=__atomic_load_n(&control_reg,__ATOMIC_RELAXED), saved_pc=pc;
        const u64 cycles=g_dsp_cycles;
        const u16 op0=iram[0],op1=iram[1],op2=iram[2];
        __typeof__(r) regs=r;
        if(!(control&CR_HALT)||cadence.active){
            dsp_leave();nx_fail(NULL,0,"DSP cadence fixture requires unused halted synthetic core");
        }
        /* Exact, asset-free original DSP instruction pair: NOP; always
         * jump to zero. No audio, memory bus, mailbox or fake IRQ work. */
        iram[0]=0x0000u;iram[1]=0x029fu;iram[2]=0u;pc=0;g_dsp_cycles=0;
        cadence=(NxDspCadence){true,lane+1u,batch?DSP_ACTIVE_QUANTA:1u,UINT_MAX,
            nx_monotonic_ticks(),0,hz,0,0,0,0,0};
        cadence.end=cadence.start+span;
        __atomic_store_n(&control_reg,control&~(CR_HALT|CR_INIT|CR_INIT_CODE),__ATOMIC_RELEASE);
        dsp_leave();
        svcSleepThread(ns+8000000ull);
        dsp_enter();
        const NxDspCadence result=cadence;
        const u64 counted=g_dsp_cycles;
        const bool parity=pc==(result.steps&1u)&&!memcmp(&regs,&r,sizeof r)&&
            counted==result.steps+result.clipped&&result.halted==0&&
            !__atomic_load_n(&dsp_fault,__ATOMIC_ACQUIRE);
        iram[0]=op0;iram[1]=op1;iram[2]=op2;pc=saved_pc;g_dsp_cycles=cycles;
        cadence.active=false;
        __atomic_store_n(&control_reg,control,__ATOMIC_RELEASE);
        dsp_leave();
        if(!parity||!result.steps||result.observed_core==UINT_MAX||counted>81000000u*span/hz)
            nx_fail(NULL,0,"native DSP cadence fixture opcode/order/budget mismatch lane=%u",lane);
        const u64 yield_us=result.yield_ticks*1000000u/hz;
        nx_log("[dsp-cadence-lane] lane=%u active_quanta=%u wall_ms=%u core=%u steps=%llu clipped=%llu yields=%llu yield_us=%llu",
            lane,result.limit,DSP_CADENCE_MS,result.observed_core,(unsigned long long)result.steps,
            (unsigned long long)result.clipped,(unsigned long long)result.yields,(unsigned long long)yield_us);
        retired[batch]+=result.steps;clipped[batch]+=result.clipped;yields[batch]+=result.yields;kernel_us[batch]+=yield_us;
    }
    nx_log("[dsp-cadence-pass] native synthetic ABBA duration_each_ms=%u priority=%d preferred_core=%d affinity=%llX query=%08X/%08X old_steps=%llu batch_steps=%llu old_clipped=%llu batch_clipped=%llu old_yields=%llu batch_yields=%llu old_yield_us=%llu batch_yield_us=%llu",
        DSP_CADENCE_MS,priority,core,(unsigned long long)affinity,pr,cp,
        (unsigned long long)retired[0],(unsigned long long)retired[1],(unsigned long long)clipped[0],
        (unsigned long long)clipped[1],(unsigned long long)yields[0],(unsigned long long)yields[1],
        (unsigned long long)kernel_us[0],(unsigned long long)kernel_us[1]);
}
#endif
void nx_dsp_pump(void) {
    if(!dsp_ready)return;
#ifdef METALCOMP_HOST_TEST
    run_dsp((tb_now()-dsp_epoch)*2u,8192u);
#else
    unsigned fault=__atomic_load_n(&dsp_fault,__ATOMIC_ACQUIRE);
    if(fault)nx_fail(NULL,0,"DSP worker fault %u a=%08X b=%08X",fault,dsp_fault_a,dsp_fault_b);
#endif
}
void nx_dsp_cleanup(void){
#ifndef METALCOMP_HOST_TEST
    if(dsp_worker_up){
        __atomic_store_n(&dsp_worker_stop,true,__ATOMIC_RELEASE);
        threadWaitForExit(&dsp_worker);threadClose(&dsp_worker);dsp_worker_up=false;
    }
#endif
    dsp_ready=false;
}
int dsp_take_cpu_interrupt(void) { return nx_exchange(&cpu_irq_pending, 0) != 0; }

int dsp_init(u8 *aram, u32 aram_size) {
    if (!aram || aram_size != 0x01000000u) return 0;
    g_aram = aram;
    g_aram_mask = aram_size - 1;
    memcpy(irom, nx_free_irom, sizeof irom);
    memcpy(coef, nx_free_coef, sizeof coef);
    build_tables();
    memset(&r, 0, sizeof r);
    for (int i = 0; i < 0x1000; i++) iram[i] = 0x0021;
    for (int i = 0; i < 4; i++) r.wr[i] = 0xFFFF;
    r.sr |= SR_INT_ENABLE | SR_EXT_INT_ENABLE;
    control_reg = CR_INIT | CR_HALT;
    dsp_epoch = tb_now();
    g_dsp_cycles=0;
    dsp_ready=true;
#ifndef METALCOMP_HOST_TEST
    mutexInit(&dsp_mutex);
    dsp_worker_stop=false;dsp_fault=0;
    Result rc=threadCreate(&dsp_worker,dsp_thread_main,NULL,NULL,0x20000,0x2C,2);
    if(R_FAILED(rc))nx_fail(NULL,0,"DSP worker create %08X",rc);
    rc=threadStart(&dsp_worker);
    if(R_FAILED(rc)){threadClose(&dsp_worker);nx_fail(NULL,0,"DSP worker start %08X",rc);}
    dsp_worker_up=true;
    nx_log("DSP core: pinned D + free IROM/coef; native dedicated device worker on core2");
#else
    nx_log("DSP core: pinned D + free IROM/coef; host test pump");
#endif
    return 1;
}
"""
    # All control-register accesses participate in the atomic snapshots above.
    # This is deliberately strict: a changed donor must not leave a plain access.
    for old,new,count in (
        ("control_reg |= CR_HALT", "__atomic_fetch_or(&control_reg,CR_HALT,__ATOMIC_ACQ_REL)", 1),
        ("control_reg|=CR_HALT", "__atomic_fetch_or(&control_reg,CR_HALT,__ATOMIC_ACQ_REL)", 1),
        ("control_reg &= ~CR_EXTERNAL_INT", "__atomic_fetch_and(&control_reg,(u16)~CR_EXTERNAL_INT,__ATOMIC_ACQ_REL)", 1),
        ("control_reg &= ~CR_INIT_CODE", "__atomic_fetch_and(&control_reg,(u16)~CR_INIT_CODE,__ATOMIC_ACQ_REL)", 1),
        ("control_reg = val", "__atomic_store_n(&control_reg,val,__ATOMIC_RELEASE)", 1),
        ("control_reg = CR_INIT | CR_HALT", "__atomic_store_n(&control_reg,CR_INIT|CR_HALT,__ATOMIC_RELEASE)", 1),
        ("control_reg & CR_INIT", "__atomic_load_n(&control_reg,__ATOMIC_RELAXED) & CR_INIT", 2),
        ("control_reg & CR_HALT", "__atomic_load_n(&control_reg,__ATOMIC_RELAXED) & CR_HALT", 1),
        ("control_reg&CR_HALT", "__atomic_load_n(&control_reg,__ATOMIC_RELAXED)&CR_HALT", 4),
    ):
        if src.count(old)!=count:
            raise ValueError(f"changed DSP atomic access inventory: {old!r}, want {count}, got {src.count(old)}")
        src=src.replace(old,new)
    if len(re.findall(r"(?<!&)\bcontrol_reg\b",src))!=1:
        raise ValueError("unexpected non-atomic DSP control access")
    update(out/"dsp.c","/* Local GPLv3 adaptation of locked D runtime/dsp/dsp.c. */\n"+src)
    return out/"dsp.c"
