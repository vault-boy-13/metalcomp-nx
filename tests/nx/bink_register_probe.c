/* Synthetic state for the pinned Bink image-loop differential, injected
 * into compiler stdin by the probe. No original data are stored here. */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <setjmp.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
typedef struct {u32 r[32],ctr,lr,cr,xer;u64 fp[32];} PPCContext;
#define PPC_INLINE static inline
#include "ppc_memory.inc"
static u8 *ma,*mb;
u8 *g_mem;
static PPCContext *active;
static u64 event_hash;
static unsigned polls,events,interval,g_poll_countdown;
static u32 fault_addr,fault_flags;
static jmp_buf trap;
static bool observe;
#define NOIPA __attribute__((noipa))
static void witness(u32 a,u32 b){event_hash=(event_hash^((u64)a<<32|b))*1099511628211ull;}
static void mutate(void){
    if(!observe)return;
    witness(active->r[0],active->r[23]);witness(active->r[11],active->ctr);
    active->r[23]^=4u;active->cr^=0x84000000u;active->xer+=3u;
    active->fp[(events+polls)&31]^=0xA5F0E943DE1BULL;
    if(active->ctr>2u && ((events+polls)&3u)==0u)--active->ctr;
}
_Noreturn void nx_bus_fault(u32 ea,u32 size,int wr,const void *at){(void)at;fault_addr=ea;fault_flags=(size<<1)|(u32)wr;longjmp(trap,1);}
u16 mmio_read16(u32 ea){events++;witness(ea,16);mutate();return (u16)(ea&63);}
u32 mmio_read32(u32 ea){events++;witness(ea,32);mutate();return 0x21300u+(ea&0x3cu);}
void mmio_write32(u32 ea,u32 v){events++;witness(ea,v);mutate();}
NOIPA u16 ld16(u32 ea){if(IS_MMIO(ea))return mmio_read16(ea);u16 v;memcpy(&v,ppc_ram_span(ea,sizeof v,0),sizeof v);return ppc_bswap16(v);}
NOIPA u32 ld32(u32 ea){if(IS_MMIO(ea))return mmio_read32(ea);u32 v;memcpy(&v,ppc_ram_span(ea,sizeof v,0),sizeof v);return ppc_bswap32(v);}
NOIPA void st32(u32 ea,u32 v){if(IS_MMIO(ea)){mmio_write32(ea,v);return;}v=ppc_bswap32(v);memcpy(ppc_ram_span(ea,sizeof v,1),&v,sizeof v);}
#include "bink_convert.h"
static inline u32 rotl32(u32 a,unsigned n){return (a<<n)|(a>>((32-n)&31));}
static NOIPA void ppc_poll(PPCContext *c){if(observe){++polls;witness(c->r[25],c->ctr);witness(c->r[24],c->r[2]);mutate();}g_poll_countdown=interval;}
#define PPC_POLL(c) do { if(--g_poll_countdown==0)ppc_poll(c); } while(0)
/* GENERATED_LOOP_FIXTURE */
static u32 rng;
static u32 next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static void row16(u32 a,u16 v){v=ppc_bswap16(v);memcpy(g_mem+a,&v,2);}
static void row32(u32 a,u32 v){v=ppc_bswap32(v);memcpy(g_mem+a,&v,4);}
static PPCContext setup(u8 *ram,unsigned seed,unsigned alias,unsigned mmio,unsigned count,unsigned overlap,unsigned fail){
    g_mem=ram; rng=seed;
    PPCContext c={0};
    for(unsigned a=15;a<=25;++a)c.r[a]=(a<24?(0x10000u+0x1000u*(a-15u)):(0x27000u+0x2000u*(a-24u)))|alias;
    for(unsigned lane=0;lane<4;++lane)
        for(unsigned i=0;i<0x1000u;i+=4u)row32(0x10000u+0x1000u*lane+i,(0x21000u+((i+lane*11u)&0x3FCu))|alias);
    for(unsigned i=0;i<0x1000u;i+=4u){
        row32(0x14000u+i,next()&0x003F003Fu);
        row32(0x15000u+i,next()&0x003F003Fu);
        row32(0x18000u+i,next()&0x1FCu);
        row32(0x21000u+i,next());
    }
    for(unsigned i=0;i<0x400u;i+=2u){
        row16(0x16000u+i,(u16)(next()&0x1F1Fu));row16(0x17000u+i,(u16)(next()&0x1F1Fu));
    }
    if(overlap==1)c.r[25]=c.r[24];
    if(overlap==2){c.r[24]=0x21001u|alias;c.r[25]=0x21903u|alias;}
    if(mmio&1)c.r[15]=0xCC000000u;
    if(mmio&2)c.r[25]=0xCC001000u;
    if(fail==1)c.r[15]=MEM_SIZE-2u;
    if(fail==2)c.r[25]=0xC17FFFFEu;
    if(fail==3)c.r[21]=MEM_SIZE-1u;
    c.ctr=count;c.r[2]=seed;c.lr=0x8036DB78u;c.cr=next();c.xer=next();
    for(unsigned i=0;i<32;++i)c.fp[i]=((u64)next()<<32)|next();
    return c;
}
typedef struct {unsigned polls,events,count;u32 badaddr,badflags;u64 hash;} Trace;
static Trace run(void (*fn)(PPCContext *),PPCContext *c,u8 *ram,unsigned step,unsigned start){
    g_mem=ram;active=c;polls=events=0;g_poll_countdown=start;interval=step;
    fault_addr=fault_flags=0;event_hash=1469598103934665603ull;
    if(setjmp(trap)==0)fn(c);
    return (Trace){polls,events,g_poll_countdown,fault_addr,fault_flags,event_hash};
}
static u64 digest(const u8 *ram){u64 d=1469598103934665603ull;for(unsigned i=0x21000u;i<0x2a800u;++i)d=(d^ram[i])*1099511628211ull;return d;}
static void bench(void (*fn)(PPCContext *),const char *name){
    PPCContext c0=setup(ma,23456,0,0,96,0,0);
    observe=false;interval=11;g_poll_countdown=11;volatile u32 use=0;
    clock_t start=clock();
    for(unsigned i=0;i<6000;++i){PPCContext c=c0;active=&c;fn(&c);use^=c.r[i&31];}
    clock_t end=clock();
    printf("%s %.3f ms sink=%08X frame=%016llX\n",name,(double)(end-start)*1000.0/CLOCKS_PER_SEC,(u32)use,(unsigned long long)digest(ma));
}
int main(void){
    ma=calloc(MEM_SIZE,1);mb=calloc(MEM_SIZE,1);
    if(!ma||!mb)return 2;
    const unsigned counts[]={1,2,16,63,96};
    const u32 aliases[]={0,0x80000000u,0xC0000000u};
    unsigned tests=0,mmio_n=0,poll_n=0,faults=0;
    for(unsigned kind=0;kind<2;++kind)for(unsigned seed=1;seed<=2;++seed)
    for(unsigned a=0;a<3;++a)for(unsigned m=0;m<4;++m)for(unsigned n=0;n<5;++n){
        observe=true;
        const unsigned overlap=(seed+a+n)%3,fail=(m==0&&n<3&&kind)?n+1:0;
        const unsigned step=(seed+a+3u)*3u,first=(n+m+1u)*2u;
        memset(ma+0x21000u,0xCD,0x9800u);memset(mb+0x21000u,0xCD,0x9800u);
        PPCContext x=setup(ma,seed*12391u,aliases[a],m,counts[n],overlap,fail);
        PPCContext y=setup(mb,seed*12391u,aliases[a],m,counts[n],overlap,fail);
        Trace bx=run(kind?old:inlined,&x,ma,step,first),by=run(cached,&y,mb,step,first);
        if(memcmp(&x,&y,sizeof x)||memcmp(ma,mb,MEM_SIZE)||
           bx.polls!=by.polls||bx.events!=by.events||bx.count!=by.count||bx.hash!=by.hash||
           bx.badaddr!=by.badaddr||bx.badflags!=by.badflags||(!fail)!=(!bx.badflags)){
            fprintf(stderr,"mismatch kind=%u seed=%u alias=%08X mmio=%u ctr=%u overlap=%u fail=%u old=%08X/%u new=%08X/%u\n",kind,seed,aliases[a],m,counts[n],overlap,fail,bx.badaddr,bx.badflags,by.badaddr,by.badflags);return 1;
        }
        ++tests;if(m)++mmio_n;poll_n+=bx.polls;faults+=!!bx.badflags;
    }
    printf("Exact GPR/CR/XER/FP, polls, ordered MMIO, 24MiB RAM + packed tiles: %u cases, %u actual MMIO fixtures, %u polls, %u faults\n",tests,mmio_n,poll_n,faults);
    bench(inlined,"current inline A");bench(cached,"registers B");bench(cached,"registers B2");bench(inlined,"current inline A2");
    free(ma);free(mb);
    return 0;
}
