/* Decode GameCube BP indirect/direct texture dependencies. Register layout:
 * Dolphin VideoCommon/BPMemory.h; renderer uses native deko3d shaders. */
#ifndef METALCOMP_GX_INDIRECT_H
#define METALCOMP_GX_INDIRECT_H

#include <stdint.h>

typedef struct {
    unsigned maps, stages, fault_stage;
} GXTevPlan;

typedef enum {
    GX_TEV_OK, GX_TEV_IND_COUNT, GX_TEV_IND_TEXGEN_COUNT, GX_TEV_IND_MATRIX,
    GX_TEV_IND_WRAP, GX_TEV_IND_REFERENCE, GX_TEV_IND_LOD
} GXTevPlanResult;

static inline GXTevPlanResult gx_tev_plan(const uint32_t *bp, GXTevPlan *p) {
    *p = (GXTevPlan){0,0,0};
    const unsigned stages = ((bp[0] >> 10) & 15u) + 1u;
    const unsigned indirect = (bp[0] >> 16) & 7u;
    if (indirect > 4) return GX_TEV_IND_COUNT;
    if (indirect && (bp[0] & 15u) > 8u) return GX_TEV_IND_TEXGEN_COUNT;
    for (unsigned i = 0; i < stages; ++i) {
        const unsigned order = (bp[0x28u+i/2u] >> (12u*(i&1u))) & 0xFFFu;
        if (order & 64u) p->maps |= 1u << (order & 7u);
        const unsigned cmd = bp[0x10u+i];
        const unsigned matrix = (cmd >> 9) & 3u, mode = (cmd >> 11) & 3u;
        const unsigned bump = (cmd >> 7) & 3u, src = cmd & 3u;
        const unsigned sw = (cmd >> 13) & 7u, tw = (cmd >> 16) & 7u;
        const int use_src = indirect && (matrix || bump);
        p->fault_stage = i;
        if (sw == 7u || tw == 7u) return GX_TEV_IND_WRAP;
        if (use_src) {
            if (src >= indirect) return GX_TEV_IND_REFERENCE;
            if (mode == 3u || (!matrix && mode)) return GX_TEV_IND_MATRIX;
            p->maps |= 1u << ((bp[0x27] >> (6u*src)) & 7u);
        }
        if (use_src || sw || tw || (cmd & (1u << 20))) {
            p->stages |= 1u << i;
            if ((order&64u) && (cmd&(1u<<19))) {
                const unsigned map=order&7u, b=map<4u?map:map+0x1Cu;
                const unsigned filter=(bp[0x80u+b]>>5)&7u;
                const unsigned lod=(bp[0x84u+b]>>8)&255u;
                if(filter>=2u&&filter<=5u&&lod>=16u&&(bp[0x88u+b]&0xFFFFFu))
                    return GX_TEV_IND_LOD;
            }
        }
    }
    return GX_TEV_OK;
}

#endif
