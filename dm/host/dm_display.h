#pragma once
#include <stdint.h>

// Persisted mode 1 also backs the temporary override. Never restore a
// session after a relaunch or after another physical display takes over.
enum { DM_DISPLAY_AUTO, DM_DISPLAY_LOCAL, DM_DISPLAY_ONCE };
typedef struct { int mode, speed, light; } dm_display_settings;
static inline dm_display_settings dm_display_defaults(void) {
    return (dm_display_settings){DM_DISPLAY_AUTO,100,80};
}
static inline int dm_display_valid(dm_display_settings p) {
    return p.mode>=0 && p.mode<=2 && p.speed>=50 && p.speed<=200 && !(p.speed%10)
        && p.light>=30 && p.light<=100 && !(p.light%5);
}
dm_display_settings dm_display_read(void);
unsigned dm_display_connection(void);
void dm_display_update(int attached, int presented);
int dm_display_apply(dm_display_settings p, unsigned connection);
