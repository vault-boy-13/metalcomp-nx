#pragma once
#include "ppc_funcs.h"

_Static_assert(sizeof(PPCFuncEntry) == 16 && _Alignof(PPCFuncEntry) == 8 &&
               offsetof(PPCFuncEntry, fn) == 8, "Route D dispatch table ABI");

void ppc_mem_init(void);
extern void (*g_poll_hook)(PPCContext *c);
PPCFunc ppc_lookup(u32 addr);
void nx_checkpoint(PPCContext *c, u32 ea, const char *description);
_Noreturn void nx_fail(PPCContext *c, u32 ea, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
