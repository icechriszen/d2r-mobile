// Standalone. Uses only a newly created temporary directory.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../dm_display_store.inc"

static void expect(int mode,int speed,int light) {
    dm_display_settings p=dm_display_read();
    assert(p.mode==mode && p.speed==speed && p.light==light);
}
int main(void) {
    char dir[]="display-test-XXXXXX";
    assert(mkdtemp(dir));
    display_init(dir);
    expect(DM_DISPLAY_AUTO,100,80);
    dm_display_settings once={DM_DISPLAY_ONCE,200,30};
    assert(!dm_display_apply(once,0));
    dm_display_update(1,0);
    unsigned first=dm_display_connection();
    dm_display_update(1,1);
    assert((dm_display_connection()&3)==3);
    assert(dm_display_apply(once,first));
    dm_display_update(1,0); // temporary loss of presentation is not a disconnect
    expect(DM_DISPLAY_ONCE,200,30);
    dm_display_update(0,0);
    expect(DM_DISPLAY_LOCAL,200,30);
    dm_display_update(1,1);
    assert(!dm_display_apply(once,first)); // stale draft after reconnect
    assert(dm_display_apply(once,dm_display_connection()));
    display_init(dir);
    expect(DM_DISPLAY_LOCAL,200,30);
    assert(!dm_display_apply((dm_display_settings){1, 51, 100},0));
    assert(!dm_display_apply((dm_display_settings){1, 100, 101},0));
    assert(!dm_display_apply((dm_display_settings){3, 100, 80},0));
    assert(dm_display_apply((dm_display_settings){0, 50, 100},0));
    display_init(dir);
    expect(DM_DISPLAY_AUTO,50,100);
    FILE *f=fopen(display_file,"w");assert(f);
    fputs("v1 1 50 30 extra",f);fclose(f);
    display_init(dir);
    expect(DM_DISPLAY_AUTO,100,80);
    assert(unlink(display_file)==0 && rmdir(dir)==0);
    assert(!dm_display_apply((dm_display_settings){1,200,65},0));
    expect(DM_DISPLAY_AUTO,100,80);
    puts("Display settings PASS");
}
