#pragma once
#include <stdbool.h>

// UIKit never reads live guest objects. These requests are answered by the
// existing dm_ui_item_query / dm_ui_drop_query game-thread mailbox.
typedef struct {
    float x, y, sourceX, sourceY;
    unsigned query;
    double deadline;
    enum { XR_IDLE, XR_CLASSIFY, XR_PICK, XR_CARRY, XR_DROP, XR_RETURN, XR_SETTLE, XR_SHELF, XR_BUY_DROP } state;
    bool down, moved, place;
} DmXRStash;
typedef enum { XR_WAIT, XR_QUERY_ITEM, XR_QUERY_DROP, XR_CLICK, XR_PRESS, XR_RESTORE, XR_BUY, XR_SELL, XR_TAB } DmXROp;

static inline void xr_stash_cancel(DmXRStash *s) {
    s->down = false;
    if (s->state == XR_PICK || s->state == XR_CARRY || s->state == XR_DROP)
        s->state = XR_RETURN;
    else if (s->state == XR_CLASSIFY || s->state == XR_SHELF || s->state == XR_BUY_DROP) *s = (DmXRStash){0};
}

static inline DmXROp xr_stash_input(DmXRStash *s, int phase, float x, float y, double now) {
    if (phase == 3) { xr_stash_cancel(s); return XR_WAIT; }
    if (phase == 0 && (s->state == XR_IDLE || s->state == XR_CARRY)) {
        s->down = true;
        s->moved = false;
        if (s->state == XR_IDLE) { s->sourceX = x; s->sourceY = y; }
    }
    if (phase == 4 || !s->down) return XR_WAIT;
    s->x = x; s->y = y;
    if (phase == 1) s->moved = true;
    if (phase == 2) { s->down = false; s->place = s->moved || s->state == XR_CARRY; }
    if (s->state == XR_IDLE && (phase == 1 || phase == 2)) {
        s->state = XR_CLASSIFY;
        s->deadline = now + 1.5;
        return XR_QUERY_ITEM;
    }
    return XR_WAIT;
}

static inline DmXROp xr_stash_step(DmXRStash *s, double now, bool holding, bool busy, int result) {
    if (s->state == XR_IDLE || busy) return XR_WAIT;
    switch (s->state) {
        case XR_CLASSIFY:
            if (result < 0 && now < s->deadline) break;
            if (result == 1 && !holding) {
                s->state = XR_PICK;
                s->deadline = now + 1.5;
                return XR_PRESS;
            }
            if (result == 7 && !holding && s->moved) {
                s->state = XR_SHELF;
                break;
            }
            s->state = XR_IDLE;
            if (!s->moved && !holding && result == 2) return XR_TAB;
            if (!s->moved && !holding && result >= 0 && result != 6 && result != 10) return XR_CLICK;
            break;
        case XR_SHELF:
            if (s->down) break;
            s->state = XR_BUY_DROP;
            s->deadline = now + 1.5;
            return XR_QUERY_DROP;
        case XR_BUY_DROP:
            if (result < 0 && now < s->deadline) break;
            s->state = XR_IDLE;
            return !holding && result == 5 ? XR_BUY : XR_WAIT;
        case XR_PICK:
            if (holding) s->state = XR_CARRY;
            else if (now >= s->deadline) *s = (DmXRStash){0};
            break;
        case XR_CARRY:
            if (!holding) *s = (DmXRStash){0};
            else if (s->place) {
                s->state = XR_DROP;
                s->deadline = now + 1.5;
                return XR_QUERY_DROP;
            }
            break;
        case XR_DROP:
            if (!holding) { *s = (DmXRStash){0}; break; }
            if (result < 0 && now < s->deadline) break;
            s->state = XR_SETTLE;
            if (result == 7 && s->moved) return XR_SELL;
            return result == 5 ? XR_PRESS : XR_RESTORE;
        case XR_RETURN:
            if (holding) { s->state = XR_SETTLE; return XR_RESTORE; }
            if (now >= s->deadline) *s = (DmXRStash){0};
            break;
        case XR_SETTLE:
            if (holding) { s->state = XR_CARRY; s->place = false; }
            else *s = (DmXRStash){0};
            break;
        default: break;
    }
    return XR_WAIT;
}
