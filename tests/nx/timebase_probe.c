/* Functional reference only, no game inputs. */
#include "nx_timebase.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define HOST UINT64_C(19200000)
#define GUEST UINT64_C(40500000)
static uint64_t state=UINT64_C(0x9E3779B97F4A7C15),checks;
static uint64_t next(void){state^=state<<13;state^=state>>7;state^=state<<17;return state;}
static uint64_t reference(uint64_t d,uint64_t f,uint64_t t){return f?(uint64_t)((__uint128_t)d*t/f):0;}
static void check(uint64_t x,uint64_t f,uint64_t t){
    uint64_t a=reference(x,f,t),b=nx_tb_exact_ticks(x,f,t);
    ++checks;
    if(a!=b){fprintf(stderr,"mismatch at %" PRIu64 " hz=%" PRIu64 " guest=%" PRIu64 ": %" PRIu64 " vs %" PRIu64 "\n",x,f,t,a,b);exit(1);}
}
static void monotonic(uint64_t x){
    check(x,HOST,GUEST);check(x+1,HOST,GUEST);
    uint64_t a=nx_tb_exact_ticks(x,HOST,GUEST),b=nx_tb_exact_ticks(x+1,HOST,GUEST);
    if(b<a||b-a<2||b-a>3){fprintf(stderr,"invalid tick step at %" PRIu64 "\n",x);exit(1);}
}
static __attribute__((noipa)) uint64_t original(uint64_t d,uint64_t f){return reference(d,f,GUEST);}
static __attribute__((noipa)) uint64_t optimized(uint64_t d,uint64_t f){return nx_tb_exact_ticks(d,f,GUEST);}
static void measure(uint64_t (*fn)(uint64_t,uint64_t),const char *name){
    volatile uint64_t out=0;
    clock_t start=clock();
    for(unsigned i=0;i<12000000u;++i)
        out ^= fn((uint64_t)i*UINT64_C(2000)+UINT64_C(123),HOST);
    double ms=(double)(clock()-start)*1000.0/CLOCKS_PER_SEC;
    printf("%s %.3f ms sink=%016" PRIx64 "\n",name,ms,(uint64_t)out);
}
int main(void){
    const uint64_t wrap=(uint64_t)((((__uint128_t)UINT64_MAX+1u)*64u-1u)/135u);
    for(unsigned i=0;i<100000u;++i)monotonic(i);
    for(unsigned i=0;i<512u;++i){
        check(UINT64_MAX-i,HOST,GUEST);
        check(wrap-256u+i,HOST,GUEST);
        uint64_t epoch=UINT64_MAX-128u+i/4u,now=(uint64_t)(i%256u);
        check(now-epoch,HOST,GUEST);
    }
    if(nx_tb_exact_ticks(wrap+1u,HOST,GUEST)>=nx_tb_exact_ticks(wrap,HOST,GUEST))return 2;
    const uint64_t frequencies[]={0,1,9600,10000000u,HOST,40500000u,1000000000u,UINT64_MAX};
    const uint64_t targets[]={GUEST,HOST,UINT64_MAX};
    for(unsigned i=0;i<1000000u;++i){
        uint64_t d=next();
        check(d,HOST,GUEST);
        if(d<wrap)monotonic(d);
        else check(d+1u,HOST,GUEST);
        check(d,frequencies[i%8],targets[(i/8)%3]);
    }
    printf("exact checks=%" PRIu64 "; standard monotonic increments 2/3; modulo wrap + zero/nonstandard fallback covered\n",checks);
    measure(original,"original A");
    measure(optimized,"fixed B");
    measure(optimized,"fixed B2");
    measure(original,"original A2");
}
