
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "audio_fifo.h"

static NxAudioFifo q;
static unsigned count;
#define CHECK(x) do { ++count; if(!(x)){fprintf(stderr,"%s:%d: %s\n",__FILE__,__LINE__,#x); exit(1);} } while(0)
enum { BLOCKS=10000 };
static void fill(int16_t *p,unsigned id){
    uint32_t seed=id^0x18C0A2EFu;
    for(unsigned i=0;i<NX_AUDIO_PCM_SAMPLES;++i){
        seed=seed*1664525u+1013904223u;p[i]=(int16_t)(seed>>16);
    }
}
static void edge_test(void){
    q.read_index=q.write_index=UINT32_MAX-7u;
    int16_t block[NX_AUDIO_PCM_SAMPLES];
    CHECK(!nx_audio_fifo_peek(&q));
    for(unsigned i=0;i<NX_AUDIO_FIFO_SLOTS;i++){
        fill(block,i);CHECK(nx_audio_fifo_push(&q,block));
    }
    const int16_t *first=nx_audio_fifo_peek(&q);
    CHECK(first&&nx_audio_fifo_size(&q)==NX_AUDIO_FIFO_SLOTS);
    fill(block,0);CHECK(!memcmp(first,block,sizeof block));
    for(unsigned x=0;x<10;++x)CHECK(!nx_audio_fifo_push(&q,block));
    CHECK(!memcmp(first,block,sizeof block));
    for(unsigned i=0;i<NX_AUDIO_FIFO_SLOTS;i++){
        fill(block,i);
        const int16_t *p=nx_audio_fifo_peek(&q);
        CHECK(p&&!memcmp(block,p,sizeof block));
        nx_audio_fifo_retire(&q);
    }
    CHECK(!nx_audio_fifo_size(&q)&&!nx_audio_fifo_peek(&q));
}
static DWORD WINAPI copy_worker(void *arg){
    (void)arg;
    int16_t block[NX_AUDIO_PCM_SAMPLES];
    for(unsigned i=0;i<BLOCKS;i++){
        const int16_t *p=NULL;
        for(unsigned n=0;n<2000000u&&!p;++n){
            p=nx_audio_fifo_peek(&q);
            if(!p&&!(n&63u))SwitchToThread();
        }
        fill(block,i);
        if(!p||memcmp(p,block,sizeof block))return i+1u;
        /* Confirm a pending consumer's memory isn't reused under producer pressure. */
        if(!(i%7u)){SwitchToThread();if(memcmp(p,block,sizeof block))return i+1u;}
        nx_audio_fifo_retire(&q);
    }
    return 0;
}
static void concurrent(void){
    q.read_index=q.write_index=0xFFFFFC00u;
    HANDLE t=CreateThread(NULL,0,copy_worker,NULL,0,NULL); CHECK(t);
    int16_t block[NX_AUDIO_PCM_SAMPLES];
    for(unsigned i=0;i<BLOCKS;++i){
        fill(block,i);
        bool ok=false;
        for(unsigned n=0;n<2000000u&&!ok;++n){
            ok=nx_audio_fifo_push(&q,block);
            if(!ok&&!(n&63u))SwitchToThread();
        }
        CHECK(ok);
    }
    CHECK(WaitForSingleObject(t,5000)==WAIT_OBJECT_0);
    DWORD rc=1;CHECK(GetExitCodeThread(t,&rc)&&rc==0);CloseHandle(t);
    CHECK(q.read_index==q.write_index&&nx_audio_fifo_size(&q)==0);
}
int main(void){
    edge_test();concurrent();
    printf("PCM FIFO %u asserts; %u ordered full blocks; sealed full/consumer-owned spans, wrapped indexes, joined\n",count,BLOCKS);
    return 0;
}
