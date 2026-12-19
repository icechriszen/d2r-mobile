#include "../Sources/dm_xr_stash.h"
#include <assert.h>
#include <stdio.h>
static DmXRStash s;
static void pick(bool drag) {
    s = (DmXRStash){0};
    assert(xr_stash_input(&s,0,.7,.6,0)==XR_WAIT);
    assert(xr_stash_input(&s,drag ? 1 : 2,.7,.6,0)==XR_QUERY_ITEM);
    assert(xr_stash_step(&s,.1,false,false,-1)==XR_WAIT);
    assert(xr_stash_step(&s,.2,false,true,1)==XR_WAIT);
    assert(xr_stash_step(&s,.3,false,false,1)==XR_PRESS);
    assert(xr_stash_step(&s,.4,true,false,-1)==XR_WAIT);
    assert(s.state==XR_CARRY);
}
int main(void) {
    for (int drag = 0; drag <= 1; ++drag) {
        pick(drag);
        if (!drag) {
            assert(xr_stash_input(&s,4,.4,.2,.5)==XR_WAIT);
            assert(xr_stash_step(&s,.6,true,false,-1)==XR_WAIT);
            assert(xr_stash_input(&s,0,.4,.2,.7)==XR_WAIT);
        }
        xr_stash_input(&s,2,.4,.2,.8);
        assert(s.sourceX==.7f && s.x==.4f);
        assert(xr_stash_step(&s,.9,true,false,-1)==XR_QUERY_DROP);
        assert(xr_stash_step(&s,1,true,false,5)==XR_PRESS);
        assert(xr_stash_step(&s,1.1,false,false,-1)==XR_WAIT && s.state==XR_IDLE);
    }
    pick(true); xr_stash_cancel(&s);
    assert(xr_stash_step(&s,.8,true,false,-1)==XR_RESTORE);
    pick(true); xr_stash_input(&s,2,.1,.9,.8);
    assert(xr_stash_step(&s,.9,true,false,-1)==XR_QUERY_DROP);
    assert(xr_stash_step(&s,1,true,false,3)==XR_RESTORE);
    pick(false); xr_stash_cancel(&s);
    assert(xr_stash_step(&s,.9,true,true,-1)==XR_WAIT);
    assert(xr_stash_step(&s,1,true,false,-1)==XR_RESTORE);
    s=(DmXRStash){0};
    xr_stash_input(&s,0,.4,.1,0); xr_stash_input(&s,2,.4,.1,.1);
    assert(xr_stash_step(&s,.2,false,false,0)==XR_CLICK);
    xr_stash_input(&s,0,.4,.1,1); xr_stash_input(&s,2,.4,.1,1.1);
    assert(xr_stash_step(&s,1.2,false,false,1)==XR_PRESS);
    assert(xr_stash_step(&s,3,false,false,-1)==XR_WAIT && s.state==XR_IDLE);
    // Tabs use the host tab dispatcher. Never trigger a purchase on
    // cancellation, a stale response, a simple tap or a non-bag drop.
    xr_stash_input(&s,0,.2,.1,0); xr_stash_input(&s,2,.2,.1,.1);
    assert(xr_stash_step(&s,.2,false,false,2)==XR_TAB);
    for (int i = 0; i < 5; ++i) {
        s=(DmXRStash){0};
        xr_stash_input(&s,0,.25,.4,0);
        xr_stash_input(&s,i == 0 ? 2 : 1,.7,.6,.15);
        DmXROp op = xr_stash_step(&s,.25,false,false,7);
        if (!i) { assert(op==XR_CLICK); continue; }
        assert(s.state==XR_SHELF && op==XR_WAIT);
        assert(xr_stash_step(&s,.3,false,false,5)==XR_WAIT);
        xr_stash_input(&s,2,.7,.6,.4);
        assert(xr_stash_step(&s,.5,false,false,-1)==XR_QUERY_DROP);
        if (i==1) xr_stash_cancel(&s);
        op=xr_stash_step(&s,2.2,false,false,i==2 ? 3 : i==3 ? -1 : 5);
        assert(op==(i==4 ? XR_BUY : XR_WAIT) && s.state==XR_IDLE);
    }
    pick(true); xr_stash_input(&s,2,.25,.4,.7);
    assert(xr_stash_step(&s,.8,true,false,-1)==XR_QUERY_DROP);
    assert(xr_stash_step(&s,.9,true,false,7)==XR_SELL);
    pick(true); xr_stash_input(&s,2,.25,.4,.7);
    assert(xr_stash_step(&s,.8,true,false,-1)==XR_QUERY_DROP);
    xr_stash_cancel(&s);
    assert(xr_stash_step(&s,.9,true,false,7)==XR_RESTORE);
    puts("XREAL inventory checks passed");
}
