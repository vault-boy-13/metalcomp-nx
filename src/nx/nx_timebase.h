/* Exact unsigned Gekko timebase conversion, keeping the previous floor and
 * modulo-u64 semantics. Switch's 19.2 MHz architected counter -> 40.5 MHz
 * Gekko ticks is exactly 135 / 64; the normal path needs no wide divide. */
#ifndef METALCOMP_NX_TIMEBASE_H
#define METALCOMP_NX_TIMEBASE_H
#include <stdint.h>
static inline uint64_t nx_tb_exact_ticks(uint64_t delta,uint64_t native_hz,uint64_t guest_hz) {
    if (native_hz==19200000u && guest_hz==40500000u)
        return (delta>>6)*135u + (((delta&63u)*135u)>>6);
    return native_hz?(uint64_t)((__uint128_t)delta*guest_hz/native_hz):0;
}
#endif
