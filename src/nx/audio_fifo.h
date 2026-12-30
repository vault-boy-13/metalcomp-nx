#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum { NX_AUDIO_FRAMES=960, NX_AUDIO_PCM_SAMPLES=NX_AUDIO_FRAMES*2, NX_AUDIO_FIFO_SLOTS=16 };
_Static_assert((NX_AUDIO_FIFO_SLOTS&(NX_AUDIO_FIFO_SLOTS-1))==0,"audio FIFO needs power-of-two capacity");
_Static_assert(__atomic_always_lock_free(sizeof(uint32_t),0),"audio FIFO indexes must be native atomics");

/* One guest-owner producer, one native audout consumer. The source block is
 * immutable from publication through retirement; both indexes wrap on u32. */
typedef struct {
    uint32_t write_index,read_index;
    int16_t blocks[NX_AUDIO_FIFO_SLOTS][NX_AUDIO_PCM_SAMPLES];
} NxAudioFifo;
static inline bool nx_audio_fifo_push(NxAudioFifo *q,const int16_t *src) {
    const uint32_t w=__atomic_load_n(&q->write_index,__ATOMIC_RELAXED);
    if(w-__atomic_load_n(&q->read_index,__ATOMIC_ACQUIRE)>=NX_AUDIO_FIFO_SLOTS)return false;
    memcpy(q->blocks[w&(NX_AUDIO_FIFO_SLOTS-1)],src,sizeof q->blocks[0]);
    __atomic_store_n(&q->write_index,w+1u,__ATOMIC_RELEASE);
    return true;
}
static inline const int16_t *nx_audio_fifo_peek(NxAudioFifo *q) {
    const uint32_t r=__atomic_load_n(&q->read_index,__ATOMIC_RELAXED);
    if(r==__atomic_load_n(&q->write_index,__ATOMIC_ACQUIRE))return NULL;
    return q->blocks[r&(NX_AUDIO_FIFO_SLOTS-1)];
}
static inline void nx_audio_fifo_retire(NxAudioFifo *q) {
    const uint32_t r=__atomic_load_n(&q->read_index,__ATOMIC_RELAXED);
    __atomic_store_n(&q->read_index,r+1u,__ATOMIC_RELEASE);
}
/* Approximate on producer/worker during activity; exact after join. */
static inline unsigned nx_audio_fifo_size(const NxAudioFifo *q) {
    const uint32_t r=__atomic_load_n(&q->read_index,__ATOMIC_ACQUIRE);
    const uint32_t w=__atomic_load_n(&q->write_index,__ATOMIC_ACQUIRE);
    const uint32_t n=w-r;
    return n<NX_AUDIO_FIFO_SLOTS?n:NX_AUDIO_FIFO_SLOTS;
}
