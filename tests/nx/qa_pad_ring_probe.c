#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "qa_pad_ring.h"

int main(void){
    /* Exact trace: old pulse was armed in scratch, press committed after 20
       retraces, then the old press-relative watchdog killed the live game. */
    NxQaPulse t={.phase=NXQP_WAIT,.phase_vi=4526,.duration=18,.tap=true};
    for(uint32_t vi=4526;vi<4546;++vi){
        assert(nx_qa_expired(&t,vi)==NXQP_ACTIVE);
        assert(nx_qa_gate(&t,vi,12,13)==NXQP_UNCHANGED&&t.phase==NXQP_WAIT);
    }
    assert(nx_qa_gate(&t,4546,0,13)==NXQP_PRESS&&t.first_vi==4546);
    for(unsigned j=1;j<=12;++j)assert(nx_qa_gate(&t,4546+j,j,13)==NXQP_PRESS);
    nx_qa_press_observed(&t,4621);
    /* Last scratch writes must be neutral immediately, not remain held until
       a slot eligible for a separately acknowledged neutral sample. */
    for(uint32_t vi=4622;vi<=4740;++vi){
        assert(nx_qa_expired(&t,vi)==NXQP_ACTIVE);
        assert(nx_qa_gate(&t,vi,12,13)==NXQP_NEUTRAL&&t.phase==NXQP_WAIT_NEUTRAL);
    }
    assert(nx_qa_gate(&t,4741,0,13)==NXQP_NEUTRAL&&t.phase==NXQP_RELEASING);
    assert(nx_qa_expired(&t,4801)==NXQP_ACTIVE);
    assert(nx_qa_expired(&t,4921)==NXQP_NO_NEUTRAL_CONSUMER);

    /* A nested retrace after swap but before decoder return never admits the
       tap twice; neutral may be written first, then press observed later. */
    t=(NxQaPulse){.phase=NXQP_WAIT,.phase_vi=1,.duration=18,.tap=true};
    assert(nx_qa_gate(&t,2,0,13)==NXQP_PRESS);
    assert(nx_qa_gate(&t,17,0,13)==NXQP_NEUTRAL&&t.phase==NXQP_RELEASING);
    nx_qa_press_observed(&t,18);
    assert(t.phase_vi==17&&nx_qa_gate(&t,19,1,13)==NXQP_NEUTRAL);

    t=(NxQaPulse){.phase=NXQP_WAIT,.phase_vi=UINT32_MAX-7,.duration=20};
    assert(nx_qa_gate(&t,UINT32_MAX-7,1,6)==NXQP_UNCHANGED);
    assert(nx_qa_gate(&t,UINT32_MAX-6,0,6)==NXQP_PRESS);
    nx_qa_press_observed(&t,8);
    assert(nx_qa_gate(&t,8,0,6)==NXQP_PRESS);
    assert(nx_qa_gate(&t,12,1,6)==NXQP_PRESS);
    assert(nx_qa_gate(&t,13,1,6)==NXQP_NEUTRAL&&t.phase==NXQP_WAIT_NEUTRAL);
    assert(nx_qa_gate(&t,15,0,6)==NXQP_NEUTRAL&&t.phase==NXQP_RELEASING);
    t=(NxQaPulse){.phase=NXQP_WAIT,.phase_vi=12,.duration=18,.tap=true};
    assert(nx_qa_expired(&t,192)==NXQP_NO_FRESH_PRESS);
    assert(nx_qa_gate(&t,100,0,13)==NXQP_PRESS);
    assert(nx_qa_expired(&t,280)==NXQP_NO_PRESS_CONSUMER);
    nx_qa_press_observed(&t,201);
    assert(nx_qa_expired(&t,381)==NXQP_NO_FRESH_NEUTRAL);
    puts("PASS: live full-ring trace, sticky neutral, nested swap, exact independent deadlines, analog/wrap");
}
