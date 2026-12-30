/* Optional, exact RAM-only acceleration for the pinned Bink video buffer
 * clear (f_8027B7A8 word-loop, return address 8030AB10). The caller has already
 * built r0/r5/r6/r7/CTR. Only plain zero-filled MEM1 is batched, with the
 * original register/progress values at each real PPC poll. A refused span
 * or state resumes the unchanged original loop at its current registers. */
#ifndef METALCOMP_BINK_FILL_H
#define METALCOMP_BINK_FILL_H

static inline bool nx_try_bink_video_clear(PPCContext *c){
    /* 64 KiB minimum to avoid perturbing small/shared general fills. */
    if(c->lr!=0x8030AB10u || c->ctr<0x4000u || c->ctr>0x100000u) return false;
    for(;;){
        const u32 ea=c->r[7], ctr=c->ctr, left_to_poll=g_poll_countdown;
        const u32 alias=ea&0xFE000000u, off=ea&0x01FFFFFFu;
        if(!ctr||ctr>0x100000u||!left_to_poll||c->r[0]||c->r[4]||c->r[5]||ea&3u||
           (alias!=0u&&alias!=0x80000000u&&alias!=0xC0000000u)||
           off>=MEM_SIZE||(ctr<<2)>MEM_SIZE-off) return false;
        const u32 n=ctr<left_to_poll?ctr:left_to_poll;
        memset(ppc_ram_span(ea,n<<2,1),0,n<<2);
        c->r[7]=ea+(n<<2);c->ctr=ctr-n;
        if(n==ctr){
            /* Last original iteration does not execute PPC_POLL. */
            g_poll_countdown=left_to_poll-(n-1u);
            return true;
        }
        g_poll_countdown=0;
        ppc_poll(c);
    }
}
#endif
