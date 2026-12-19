// 原有输入单测不加载云存档面板；完整状态机另由 sync/tests 覆盖。
// Existing input tests do not load cloud panels; sync/tests covers the full state machine.
#include "../../sync/dm_sync_ui.h"
int dm_sync_ui_close_pointer(int phase,int hit){(void)phase;(void)hit;return 0;}
int dm_display_slider(uint64_t r,int x,int y,int phase){(void)r;(void)x;(void)y;(void)phase;return 0;}
void dm_display_page_open(void){}
int dm_sync_ui_active(void){return 0;}
uint64_t dm_sync_ui_modal(uint64_t root){(void)root;return 0;}
int dm_sync_ui_key(int key,int down){(void)key;(void)down;return 0;}
void dm_sync_ui_on_message(const char *category,const char *action,const char *argument){(void)category;(void)action;(void)argument;}
uint64_t dm_sync_ui_filter(uint64_t buttons,int32_t *lx,int32_t *ly,int32_t *rx,int32_t *ry){(void)lx;(void)ly;(void)rx;(void)ry;return buttons;}

#include "../../growth/dm_growth_ui.h"
int dm_growth_ui_active(void){return 0;}
uint64_t dm_growth_ui_modal(uint64_t root){(void)root;return 0;}
int dm_growth_ui_key(int key,int down){(void)key;(void)down;return 0;}
uint64_t dm_growth_points_hit(uint64_t r,int x,int y){(void)r;(void)x;(void)y;return 0;}
int dm_growth_points_pointer(int phase,int hit){(void)phase;(void)hit;return 0;}
int dm_growth_points_key(int key,int down){(void)key;(void)down;return 0;}
void dm_growth_ui_on_message(const char *category,const char *action,const char *argument){(void)category;(void)action;(void)argument;}
uint64_t dm_growth_ui_filter(uint64_t buttons,int32_t *lx,int32_t *ly,int32_t *rx,int32_t *ry){(void)lx;(void)ly;(void)rx;(void)ry;return buttons;}

void dm_growth_ui_open(void){}
void dm_growth_ui_pump(uint64_t r){(void)r;}
void dm_growth_ui_mode_leave(void){}

int dm_growth_ui_close_pointer(int phase,int hit){(void)phase;(void)hit;return 0;}
