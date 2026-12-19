#include "dm_display_pointer.h"
#include <math.h>

static double clamp(double value) {
    return fmax(0.0, fmin(1.0, value));
}

void dm_pointer_begin(DmDisplayPointer *pointer, DmDisplayPoint finger) {
    pointer->start = pointer->previous = finger;
    pointer->tracking = true;
    pointer->moved = false;
}

void dm_pointer_move(DmDisplayPointer *pointer, DmDisplayPoint finger,
                     double pad_width, double pad_height) {
    if (!pointer->tracking || pad_width <= 0 || pad_height <= 0) return;
    double dx = finger.x - pointer->start.x;
    double dy = finger.y - pointer->start.y;
    // Keep finger jitter from nudging a cursor off a small button when tapping.
    if (!pointer->moved && dx * dx + dy * dy <= 36.0) return;
    pointer->moved = true;
    pointer->cursor.x = clamp(pointer->cursor.x + (finger.x - pointer->previous.x) / pad_width);
    pointer->cursor.y = clamp(pointer->cursor.y + (finger.y - pointer->previous.y) / pad_height);
    pointer->previous = finger;
}

bool dm_pointer_end(DmDisplayPointer *pointer, bool cancelled) {
    bool tap = pointer->tracking && !pointer->moved && !cancelled;
    pointer->tracking = false;
    return tap;
}
