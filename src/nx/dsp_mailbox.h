#pragma once
#include <stdbool.h>
#include <stdint.h>

/* CPU and DSP are distinct owners. Publish each half just like the locked
 * mailbox; a concurrent consumer clears only the full flag, never payload. */
#define NX_DSP_MB_FULL UINT32_C(0x80000000)
#define NX_DSP_CR_MASK UINT16_C(0x0C07)
#define NX_DSP_CR_STROBES UINT16_C(0x0003)
_Static_assert(__atomic_always_lock_free(sizeof(uint16_t),0),"DSP control must use a native atomic");
_Static_assert(__atomic_always_lock_free(sizeof(uint32_t),0),"DSP mailbox must use a native atomic");

static inline uint16_t nx_dsp_mb_hi(const uint32_t *p) {
    return (uint16_t)(__atomic_load_n(p,__ATOMIC_ACQUIRE)>>16);
}
static inline uint16_t nx_dsp_mb_lo(uint32_t *p) {
    return (uint16_t)__atomic_fetch_and(p,~NX_DSP_MB_FULL,__ATOMIC_ACQ_REL);
}
static inline void nx_dsp_mb_write(uint32_t *p,uint16_t v,bool high) {
    uint32_t old=__atomic_load_n(p,__ATOMIC_ACQUIRE),next;
    do{
        next=high?((old&UINT32_C(0x0000FFFF))|((uint32_t)(v&UINT16_C(0x7FFF))<<16))
                 :((old&UINT32_C(0xFFFF0000))|v|NX_DSP_MB_FULL);
    }while(!__atomic_compare_exchange_n(p,&old,next,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE));
}

/* The CPU owns the MMIO backing register and its W1C bits. The DSP state has
 * no reset/external/init/other control transition when those bits match.
 * Store the complete original value, but only at a CAS linearization point;
 * any intervening device mutation must take the unchanged locked path. */
static inline bool nx_dsp_cr_same_write(uint16_t *p,uint16_t old,uint16_t val) {
    return !(val&NX_DSP_CR_STROBES) && !((old^val)&NX_DSP_CR_MASK) &&
           __atomic_compare_exchange_n(p,&old,val,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
