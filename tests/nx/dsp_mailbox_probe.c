
/* No ROM or game assets: strict sequential reference and two real workers. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "dsp_mailbox.h"

static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1);} } while(0)
static uint32_t prng=0x9DE10461u;
static uint32_t rand32(void) {
    prng^=prng<<13;prng^=prng>>17;prng^=prng<<5;return prng;
}
static void seq_diff(void) {
    uint32_t legacy[2]={0x0000FFFFu,0xF1230000u},native[2]={legacy[0],legacy[1]};
    for(unsigned i=0;i<500000u;++i){
        unsigned k=rand32()&1u, op=rand32()&3u;
        uint16_t val=(uint16_t)rand32();
        switch(op){
          case 0:
            nx_dsp_mb_write(&native[k],val,true);
            legacy[k]=((legacy[k]&0xFFFFu)|((uint32_t)val<<16))&0x7FFFFFFFu;
            break;
          case 1:
            nx_dsp_mb_write(&native[k],val,false);
            legacy[k]=(legacy[k]&0xFFFF0000u)|val|0x80000000u;
            break;
          case 2:
            CHECK(nx_dsp_mb_hi(&native[k])==(uint16_t)(legacy[k]>>16));
            break;
          case 3:
            CHECK(nx_dsp_mb_lo(&native[k])==(uint16_t)legacy[k]);
            legacy[k]&=0x7FFFFFFFu;
            break;
        }
        CHECK(native[0]==legacy[0]&&native[1]==legacy[1]);
    }
    const uint16_t bits[]={0,1,2,4,0x0400,0x0800,0x00A8};
    for(unsigned v=0;v<=0xFFFFu;++v)
        for(unsigned j=0;j<sizeof(bits)/sizeof(*bits);++j){
            uint16_t old=(uint16_t)(v^bits[j]), a=old;
            /* Reset, external strobe, halt, INIT_CODE, INIT change: must lock. */
            bool eligible=!(v&3u)&&!((old^v)&0x0C07u);
            CHECK(nx_dsp_cr_same_write(&a,old,(uint16_t)v)==eligible);
            CHECK(a==(eligible?(uint16_t)v:old));
        }
    for(unsigned i=0;i<65536u;i++){
        uint16_t a=(uint16_t)i;
        /* Stale read after unrelated or architecturally relevant mutation. */
        CHECK(!nx_dsp_cr_same_write(&a,a^0x0080u,(uint16_t)((a^0x0080u)&~3u)));
        CHECK(a==(uint16_t)i);
    }
    uint32_t mb=0; nx_dsp_mb_write(&mb,0xFFFFu,true); CHECK(nx_dsp_mb_hi(&mb)==0x7FFFu);
    nx_dsp_mb_write(&mb,0x1234u,false); CHECK(nx_dsp_mb_hi(&mb)==0xFFFFu);
    CHECK(nx_dsp_mb_lo(&mb)==0x1234u&&nx_dsp_mb_hi(&mb)==0x7FFFu);
    CHECK(nx_dsp_mb_lo(&mb)==0x1234u&&!(nx_dsp_mb_hi(&mb)&0x8000u)); /* same bytes, no second valid mail */
}

enum { ROUNDS=30000 };
static uint32_t mailbox[2], arena[2][4], requests;
static uintptr_t payload(unsigned i,unsigned k) { return ((uintptr_t)i<<7)^(k?0x12A456u:0x42F125u); }
static bool wait_flag(unsigned k,bool full) {
    for(unsigned n=0;n<2000000u;++n){
        if(((nx_dsp_mb_hi(&mailbox[k])&0x8000u)!=0)==full)return true;
        if(!(n&63u)) SwitchToThread();
    }
    return false;
}
static bool send_(unsigned i,unsigned k){
    if(!wait_flag(k,false))return false;
    const uint32_t v=(uint32_t)payload(i,k);
    for(unsigned j=0;j<4;++j)arena[k][j]=v^(j*0x10371u);
    nx_dsp_mb_write(&mailbox[k],(uint16_t)(v>>16),true);
    nx_dsp_mb_write(&mailbox[k],(uint16_t)v,false);
    return true;
}
static bool recv_(unsigned i,unsigned k){
    if(!wait_flag(k,true))return false;
    const uint32_t want=(uint32_t)payload(i,k);
    const uint16_t high=nx_dsp_mb_hi(&mailbox[k]);
    if(!(high&0x8000u))return false;
    for(unsigned j=0;j<4;++j)if(arena[k][j]!=(want^(j*0x10371u)))return false;
    uint32_t got=((uint32_t)(high&0x7FFFu)<<16)|nx_dsp_mb_lo(&mailbox[k]);
    return got==want;
}
static DWORD WINAPI dsp_worker_test(void *unused) {
    (void)unused;
    for(unsigned i=1;i<=ROUNDS;++i){
        if(!recv_(i,0)||!send_(i,1))return i;
        __atomic_store_n(&requests,i,__ATOMIC_RELEASE);
    }
    return 0;
}
static void concurrent(void){
    HANDLE t=CreateThread(NULL,0,dsp_worker_test,NULL,0,NULL);
    CHECK(t!=NULL);
    for(unsigned i=1;i<=ROUNDS;++i)CHECK(send_(i,0)&&recv_(i,1));
    CHECK(WaitForSingleObject(t,5000)==WAIT_OBJECT_0);
    DWORD rc=1;CHECK(GetExitCodeThread(t,&rc)&&rc==0); CloseHandle(t);
    CHECK(__atomic_load_n(&requests,__ATOMIC_ACQUIRE)==ROUNDS);
    CHECK(!(nx_dsp_mb_hi(&mailbox[0])&0x8000u)&&!(nx_dsp_mb_hi(&mailbox[1])&0x8000u));
}
int main(void){
    seq_diff();concurrent();
    printf("DSP mailbox/control: %u checks, %u bidirectional published messages; no stale/full/ACK/state mismatch\n",
           checks,ROUNDS*2u);
    return 0;
}
