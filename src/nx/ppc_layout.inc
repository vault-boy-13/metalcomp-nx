/* Fixed Route D ABI, used in every generated and runtime translation unit. */
#include <limits.h>
#include <stddef.h>

_Static_assert(CHAR_BIT == 8 && sizeof(u8) == 1 && sizeof(u16) == 2 &&
               sizeof(u32) == 4 && sizeof(u64) == 8 && sizeof(float) == 4 &&
               sizeof(double) == 8 && sizeof(void *) == 8, "fixed native/guest widths");
#if !defined(__BYTE_ORDER__) || __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error The NX adapter requires a little-endian host
#endif
_Static_assert(sizeof(PPCFpr) == 16 && offsetof(PPCFpr, ps0) == 0 &&
               offsetof(PPCFpr, ps1) == 8, "paired FPR layout");
_Static_assert(sizeof(PPCContext) == 4800 && _Alignof(PPCContext) == 8 &&
               offsetof(PPCContext, r) == 0 && offsetof(PPCContext, f) == 128 &&
               offsetof(PPCContext, cr) == 640 && offsetof(PPCContext, xer_so) == 648 &&
               offsetof(PPCContext, xer_ov) == 649 && offsetof(PPCContext, xer_ca) == 650 &&
               offsetof(PPCContext, xer_bc) == 651 && offsetof(PPCContext, lr) == 652 &&
               offsetof(PPCContext, ctr) == 656 && offsetof(PPCContext, fpscr) == 660 &&
               offsetof(PPCContext, msr) == 664 && offsetof(PPCContext, gqr) == 668 &&
               offsetof(PPCContext, spr) == 700, "locked Route D PPCContext layout");
