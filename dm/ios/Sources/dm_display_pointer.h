#pragma once
#include <stdbool.h>

// Normalized game coordinates are independent of both physical screens.
typedef struct { double x, y; } DmDisplayPoint;
typedef struct {
    DmDisplayPoint cursor, start, previous;
    bool tracking, moved;
} DmDisplayPointer;

void dm_pointer_begin(DmDisplayPointer *pointer, DmDisplayPoint finger);
void dm_pointer_move(DmDisplayPointer *pointer, DmDisplayPoint finger,
                     double pad_width, double pad_height);
// Returns true only for a completed tap. Cancellation and swipes never click.
bool dm_pointer_end(DmDisplayPointer *pointer, bool cancelled);
