#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Same Horizon thread; no TLS migration. AAPCS64 non-volatile state. */
typedef struct {
    uint64_t x19_to_x30[12], sp, fpcr, fpsr, pad;
    _Alignas(16) uint64_t q8_to_q15[16];
} NxFiberFrame;

typedef struct {
    NxFiberFrame frame;
    unsigned char *stack;
    size_t bytes;
} NxFiber;

_Static_assert(offsetof(NxFiberFrame, sp) == 96 && offsetof(NxFiberFrame, fpcr) == 104 &&
               offsetof(NxFiberFrame, fpsr) == 112 && offsetof(NxFiberFrame, q8_to_q15) == 128 &&
               sizeof(NxFiberFrame) == 256 && _Alignof(NxFiberFrame) == 16 &&
               offsetof(NxFiber, frame) == 0, "ASM fiber layout");

bool nx_fiber_init(NxFiber *f, size_t stack_bytes, void (*fn)(void *), void *arg);
bool nx_fiber_ok(const NxFiber *f);
void nx_fiber_release(NxFiber *f);
void nx_fiber_swap(NxFiberFrame *from, const NxFiberFrame *to);
