#include "../Sources/dm_display_pointer.h"
#include <assert.h>
#include <math.h>

static void near(double actual, double expected) {
    assert(fabs(actual - expected) < 0.000001);
}

int main(void) {
    DmDisplayPointer p = {.cursor = {0.5, 0.5}};
    dm_pointer_begin(&p, (DmDisplayPoint){35, 27});
    dm_pointer_move(&p, (DmDisplayPoint){38, 30}, 200, 100);
    near(p.cursor.x, 0.5);
    assert(dm_pointer_end(&p, false));
    assert(!dm_pointer_end(&p, false)); // No duplicate release.
    dm_pointer_begin(&p, (DmDisplayPoint){100, 0});
    dm_pointer_move(&p, (DmDisplayPoint){120, 40}, 200, 100);
    near(p.cursor.x, 0.6);
    near(p.cursor.y, 0.9);
    dm_pointer_move(&p, (DmDisplayPoint){100, 0}, 200, 100);
    assert(!dm_pointer_end(&p, false)); // Returning to the starting position is still a swipe.
    dm_pointer_begin(&p, (DmDisplayPoint){200, 100});
    dm_pointer_move(&p, (DmDisplayPoint){800, -400}, 200, 100);
    near(p.cursor.x, 1.0);
    near(p.cursor.y, 0.0);
    assert(!dm_pointer_end(&p, true));
    dm_pointer_begin(&p, (DmDisplayPoint){49, 19});
    assert(!dm_pointer_end(&p, true)); // Detach during a tap.
    dm_pointer_move(&p, (DmDisplayPoint){0, 100}, 200, 100);
    near(p.cursor.x, 1.0);
    near(p.cursor.y, 0.0);
}
