/* Exercised at diagnostic NRO startup; not a claimed hardware result from a build. */
#include "fiber.h"

static NxFiber a, b;
static NxFiberFrame out;
static _Thread_local volatile uint64_t marker;
static uint64_t original_fpcr, original_fpsr;
static bool passed;

static uint64_t fpcr(void) { uint64_t v; __asm__ volatile ("mrs %0, fpcr" : "=r"(v)); return v; }
static uint64_t fpsr(void) { uint64_t v; __asm__ volatile ("mrs %0, fpsr" : "=r"(v)); return v; }
static void set_fp(uint64_t c, uint64_t s) {
    __asm__ volatile ("msr fpcr, %0\n\tmsr fpsr, %1" :: "r"(c), "r"(s) : "memory");
}

static void second(void *arg) {
    if (arg == &a && marker == 2 && fpcr() == original_fpcr && fpsr() == original_fpsr)
        marker = 3;
    set_fp(original_fpcr ^ (1u << 23), original_fpsr ^ 2u);
    nx_fiber_swap(&b.frame, &a.frame);
}

__attribute__((noinline))
static bool nested(void) {
    volatile uint64_t canary = UINT64_C(0x61E5D59AF4916C02);
    register uint64_t spill __asm__("x23") = UINT64_C(0x0976B3DE17C56F28);
    uint64_t native_sp;
    __asm__ volatile ("mov %0, sp" : "=r"(native_sp), "+r"(spill));
    const uint64_t control = original_fpcr ^ (1u << 22), flags = original_fpsr ^ 1u;
    set_fp(control, flags);
    marker = 2;
    nx_fiber_swap(&a.frame, &b.frame);
    __asm__ volatile ("" : "+r"(spill));
    return !(native_sp & 15u) && canary == UINT64_C(0x61E5D59AF4916C02) &&
           spill == UINT64_C(0x0976B3DE17C56F28) && marker == 3 &&
           fpcr() == control && fpsr() == flags;
}

static void first(void *arg) {
    passed = arg == &b && marker == 1 && nested();
    nx_fiber_swap(&a.frame, &out);
}

bool nx_fiber_selftest(void) {
    const uint64_t saved = marker;
    original_fpcr = fpcr();
    original_fpsr = fpsr();
    marker = 1;
    passed = false;
    if (nx_fiber_init(&a, 32768, first, &b) && nx_fiber_init(&b, 32768, second, &a))
        nx_fiber_swap(&out, &a.frame);
    const bool ok = passed && marker == 3 && fpcr() == original_fpcr && fpsr() == original_fpsr &&
                    nx_fiber_ok(&a) && nx_fiber_ok(&b);
    nx_fiber_release(&a);
    nx_fiber_release(&b);
    marker = saved;
    return ok;
}
