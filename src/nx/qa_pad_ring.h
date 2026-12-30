#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef enum { NXQP_IDLE, NXQP_WAIT, NXQP_HELD, NXQP_WAIT_NEUTRAL, NXQP_RELEASING } NxQaPhase;
typedef enum { NXQP_UNCHANGED, NXQP_PRESS, NXQP_NEUTRAL } NxQaResult;
typedef enum { NXQP_ACTIVE, NXQP_NO_FRESH_PRESS, NXQP_NO_PRESS_CONSUMER,
               NXQP_NO_FRESH_NEUTRAL, NXQP_NO_NEUTRAL_CONSUMER } NxQaTimeout;
typedef struct { NxQaPhase phase; uint32_t first_vi, phase_vi, duration; bool tap, consumed; } NxQaPulse;
enum { NXQP_STAGE_LIMIT=180u };

/* Each missing witness has its own budget. A genuine consumed tap must
 * never be classified as missing merely because its neutral batch is slow. */
static inline NxQaTimeout nx_qa_expired(const NxQaPulse *p,uint32_t vi){
    if(p->phase==NXQP_IDLE)return NXQP_ACTIVE;
    if(p->phase==NXQP_WAIT)
        return vi-p->phase_vi>=NXQP_STAGE_LIMIT?NXQP_NO_FRESH_PRESS:NXQP_ACTIVE;
    if(!p->consumed && vi-p->first_vi>=NXQP_STAGE_LIMIT)return NXQP_NO_PRESS_CONSUMER;
    if(p->phase==NXQP_WAIT_NEUTRAL && vi-p->phase_vi>=NXQP_STAGE_LIMIT)return NXQP_NO_FRESH_NEUTRAL;
    if(p->phase==NXQP_RELEASING && vi-p->phase_vi>=NXQP_STAGE_LIMIT)return NXQP_NO_NEUTRAL_CONSUMER;
    return NXQP_ACTIVE;
}

static inline void nx_qa_press_observed(NxQaPulse *p,uint32_t vi){
    p->consumed=true;
    if(p->tap&&p->phase==NXQP_HELD){p->phase=NXQP_WAIT_NEUTRAL;p->phase_vi=vi;}
}

/* Only slot zero begins an observed batch. Once the tap's original batch
 * rotates, a nested retrace before its decoder return must also be neutral.
 * The excluded cap-1 scratch slot may be neutral but is never a witness. */
static inline NxQaResult nx_qa_gate(NxQaPulse *p,uint32_t vi,unsigned index,unsigned cap){
    const bool fresh=index==0u&&cap>=2u&&cap<=13u;
    if(p->phase==NXQP_IDLE)return NXQP_UNCHANGED;
    if(p->phase==NXQP_WAIT){
        if(!fresh)return NXQP_UNCHANGED;
        p->first_vi=vi;p->phase_vi=vi;p->phase=NXQP_HELD;return NXQP_PRESS;
    }
    if(p->phase==NXQP_HELD){
        if(!(p->tap?(fresh||p->consumed):(p->consumed&&vi-p->first_vi>=p->duration)))return NXQP_PRESS;
        p->phase=NXQP_WAIT_NEUTRAL;p->phase_vi=vi;
    }
    if(p->phase==NXQP_WAIT_NEUTRAL&&fresh){p->phase=NXQP_RELEASING;p->phase_vi=vi;}
    return NXQP_NEUTRAL;
}
