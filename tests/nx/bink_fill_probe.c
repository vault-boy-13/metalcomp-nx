/* Host exact-boundary differential for the pinned Bink caller word loop.
 * Scalar RAM writes are big endian and each nonterminal iteration polls,
 * as in the original loop at 8027B7DC. No original data are required. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef uint8_t u8;
typedef uint32_t u32;
#define MEM_SIZE 0x01800000u
#define TEST_RAM (0x220000u)
typedef struct { u32 r[32],ctr,lr,cr[8]; } PPCContext;
static u8 *ram;
static u32 g_poll_countdown, ticks, scenario, stride;
static uint64_t event_digest;
static unsigned assertions;
#define ASSERT(x) do {++assertions;if(!(x)){fprintf(stderr,"%s at %d\n",#x,__LINE__);exit(1);}} while(0)

static inline u8 *ppc_ram_span(u32 ea,u32 size,int wr){
    const u32 off=ea&0x01FFFFFFu;
    if(!wr||off>TEST_RAM||size>TEST_RAM-off){fputs("fixture ram extent\n",stderr);exit(1);}
    return ram+off;
}
static void ppc_poll(PPCContext *c){
    event_digest=(event_digest^(c->r[7]+((uint64_t)c->ctr<<32)))*1099511628211ull;
    event_digest=(event_digest^(c->r[0]+((uint64_t)c->cr[0]<<32)))*1099511628211ull;
    ticks++;
    if(ticks==1&&scenario==1)c->r[0]=0xA5A5A5A5u;
    if(ticks==1&&scenario==2)c->r[7]+=4;
    if(ticks==1&&scenario==3)c->r[5]=0; /* neutral event */
    if(scenario==4)c->cr[0]=ticks&15u;
    g_poll_countdown=stride+(ticks&15u);
}
#include "bink_fill.h"

static void scalar(PPCContext *c){
    do {
        u8 *d=ppc_ram_span(c->r[7],4,1);
        d[0]=(u8)(c->r[0]>>24);d[1]=(u8)(c->r[0]>>16);
        d[2]=(u8)(c->r[0]>>8);d[3]=(u8)c->r[0];
        c->r[7]+=4;
        if(!--c->ctr)break;
        if(!--g_poll_countdown)ppc_poll(c);
    }while(true);
}
typedef struct {u32 polls,countdown;uint64_t hash;PPCContext c;bool used;} Witness;
static Witness run(PPCContext c, u8 *p, bool use, u32 initial, u32 step, u32 mode){
    ram=p;g_poll_countdown=initial;ticks=0;scenario=mode;stride=step;
    event_digest=1469598103934665603ull;
    bool ok=use&&nx_try_bink_video_clear(&c);
    if(!ok)scalar(&c);
    Witness result={ticks,g_poll_countdown,event_digest,c,ok};
    return result;
}
int main(void){
    static const u32 bounds[]={1,2,63,64,1000,139264,139265};
    static const u32 addrs[]={0x00001000u,0x80001000u,0xC0001000u};
    u8 *a=malloc(TEST_RAM),*b=malloc(TEST_RAM);
    ASSERT(a && b);
    for(unsigned m=0;m<5;++m)for(unsigned j=0;j<sizeof bounds/sizeof *bounds;++j)
    for(unsigned k=0;k<sizeof addrs/sizeof *addrs;++k){
        memset(a,0x5C,TEST_RAM);memset(b,0x5C,TEST_RAM);
        PPCContext c={0};
        c.lr=0x8030AB10u;c.ctr=139264;c.r[3]=addrs[k];c.r[6]=c.ctr;c.r[7]=addrs[k];c.cr[0]=4;
        Witness x=run(c,a,false,bounds[j],1331,m), y=run(c,b,true,bounds[j],1331,m);
        ASSERT(memcmp(a,b,TEST_RAM)==0);
        ASSERT(memcmp(&x.c,&y.c,sizeof c)==0);
        ASSERT(x.polls==y.polls && x.countdown==y.countdown && x.hash==y.hash);
        if(m!=1 || bounds[j]>=c.ctr)ASSERT(y.used);
    }
    PPCContext bad={0};
    bad.lr=0x8030AB10u;bad.ctr=0x4000u;
    bad.r[7]=0x817FFFC0u;ram=a;g_poll_countdown=100;
    ASSERT(!nx_try_bink_video_clear(&bad));
    bad.r[7]=0xCC008000u;
    ASSERT(!nx_try_bink_video_clear(&bad));
    bad.r[7]=0x80401001u;
    ASSERT(!nx_try_bink_video_clear(&bad));
    bad.lr=0x8030AB50u;bad.r[7]=0x80001000u;
    ASSERT(!nx_try_bink_video_clear(&bad));
    bad.lr=0x8030AB10u;g_poll_countdown=0;
    ASSERT(!nx_try_bink_video_clear(&bad));
    bad.r[5]=1;g_poll_countdown=100;
    ASSERT(!nx_try_bink_video_clear(&bad));
    bad.r[5]=0;bad.r[0]=1;
    ASSERT(!nx_try_bink_video_clear(&bad));
    bad.r[0]=0;bad.ctr=20;
    ASSERT(!nx_try_bink_video_clear(&bad));
    printf("PASS %u assertions, 105 scalar/bulk RAM+PPC poll paired checks\n",assertions);
    PPCContext bc={0};bc.lr=0x8030AB10u;bc.ctr=139264;bc.r[7]=0x80001000u;
    volatile uint64_t result=0;
    clock_t old=clock();
    for(unsigned i=0;i<500;++i)result ^= run(bc,a,false,1331,1331,0).hash;
    clock_t bulk=clock();
    for(unsigned i=0;i<500;++i)result ^= run(bc,b,true,1331,1331,0).hash;
    clock_t end=clock();
    printf("Host-only 500 x 557056 bytes: scalar %.3f ms bulk %.3f ms (digest %llu)\n",
        (bulk-old)*1000.0/CLOCKS_PER_SEC,(end-bulk)*1000.0/CLOCKS_PER_SEC,(unsigned long long)result);
    free(a);free(b);return 0;
}
