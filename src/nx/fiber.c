#include <stdlib.h>
#include <string.h>
#include "fiber.h"

extern void nx_fiber_trampoline(void);
static const uint64_t guard = UINT64_C(0x606a7180fc63d429);

bool nx_fiber_init(NxFiber *f, size_t stack_bytes, void (*fn)(void *), void *arg) {
    if (f->stack || !fn || stack_bytes < 4096 || (stack_bytes & 15)) return false;
    f->stack = aligned_alloc(16, stack_bytes);
    if (!f->stack) return false;
    f->bytes = stack_bytes;
    memcpy(f->stack, &guard, sizeof guard);
    memcpy(f->stack + sizeof guard, &guard, sizeof guard);
    f->frame = (NxFiberFrame){0};
    f->frame.sp = (uintptr_t)(f->stack + stack_bytes);
    f->frame.x19_to_x30[0] = (uintptr_t)fn;
    f->frame.x19_to_x30[1] = (uintptr_t)arg;
    f->frame.x19_to_x30[11] = (uintptr_t)nx_fiber_trampoline;
    __asm__ volatile ("mrs %0, fpcr" : "=r"(f->frame.fpcr));
    __asm__ volatile ("mrs %0, fpsr" : "=r"(f->frame.fpsr));
    return true;
}

bool nx_fiber_ok(const NxFiber *f) {
    if (!f->stack) return true;
    uint64_t bottom[2];
    memcpy(bottom, f->stack, sizeof bottom);
    const uintptr_t lo = (uintptr_t)f->stack;
    return bottom[0] == guard && bottom[1] == guard && !(f->frame.sp & 15) &&
           f->frame.sp >= lo + sizeof bottom && f->frame.sp <= lo + f->bytes;
}

void nx_fiber_release(NxFiber *f) {
    free(f->stack);
    *f = (NxFiber){0};
}
