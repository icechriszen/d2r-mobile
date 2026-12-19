// Native header hit tests must survive the parent content clip on mobile.
#include "../dm_cursor.c"
#include <assert.h>
uint64_t now_ns(void){return 1000000000ull;}
module_t g_mod[MAX_MOD]; int g_nmod;
static uint64_t panel, close_widget;
static int active=1, forwarded, down_hit, releases;
int dm_growth_ui_active(void){return active;}
uint64_t dm_growth_ui_modal(uint64_t root){(void)root;return active?panel:0;}
int dm_growth_ui_key(int k,int d){(void)k;(void)d;return 0;}
uint64_t dm_growth_points_hit(uint64_t root,int x,int y){(void)root;(void)x;(void)y;return 0;}
int dm_growth_points_pointer(int phase,int hit){(void)phase;(void)hit;return 0;}
static int focus_moves;
int dm_ui_hover_now(int x,int y){assert(x>=1450&&x<1540&&y>=110&&y<190);focus_moves++;return 1;}
int dm_growth_ui_close_pointer(int phase,int hit){if(phase==1){down_hit=hit;return hit;}if(phase==2){int captured=down_hit;down_hit=0;if(captured&&hit)releases++;return captured;}return 0;}
static int cloud_active, cloud_pressed, cloud_releases;
int dm_display_slider(uint64_t root,int x,int y,int phase){(void)root;(void)x;(void)y;(void)phase;return 0;}
int dm_sync_ui_active(void){return cloud_active;}
int dm_sync_ui_close_pointer(int phase,int hit){
 if(phase==1){cloud_pressed=hit;return hit;}
 int captured=cloud_pressed;cloud_pressed=0;if(captured&&hit)cloud_releases++;return captured;
}
uint64_t dm_sync_ui_modal(uint64_t r){(void)r;return cloud_active?panel:0;}
int dm_sync_ui_key(int k,int d){(void)k;(void)d;return 0;}
uint64_t dm_guest_frame(void){return 100;}
int dm_padmode_busy(void){return 0;}
int dm_padmode_current(void){return 0;}
void dm_pages_request_flip(int d){(void)d;}
int dm_runeword_list_open(void){return 0;}
void dm_runeword_list_close(void){}
void dm_runeword_button(const char*n){(void)n;}
int dm_shop_open(void){return 0;}
int dm_vault_ui_over(int x,int y){(void)x;(void)y;return 0;}
static int hit(uint64_t w,uint64_t xy){int x=(int)xy,y=(int)(xy>>32);int *r=(int*)(w+0x70);return x>=r[0]&&y>=r[1]&&x<r[0]+r[2]&&y<r[1]+r[3];}
static void dispatch(uint64_t w,void*msg){(void)w;(void)msg;forwarded++;}
static uint64_t widget(const char*name,int x,int y,int width,int height){
 uint64_t w=(uint64_t)calloc(1,0x800),vt=(uint64_t)calloc(1,0x100);
 *(uint64_t*)w=vt;*(const char**)(w+8)=name;*(uint8_t*)(w+0x50)=*(uint8_t*)(w+0x51)=1;
 *(uint64_t*)(vt+0x48)=(uint64_t)hit;*(uint64_t*)(vt+0x28)=(uint64_t)dispatch;
 int*r=(int*)(w+0x70);r[0]=x;r[1]=y;r[2]=width;r[3]=height;return w;
}
int main(void){
 // Only a released external click should ask the game thread to classify
 // the native settings hit. Direct touches are already classified.
 dm_ui_touch(0,.25f,.75f);
 dm_ui_display_tap_at(.25f,.75f);
 assert(atomic_load(&g_ut_phase)==2 && (atomic_load(&g_ut_xy)>>32)==1);
 dm_ui_touch(3,0,0);
 assert(!dm_ui_touch_active());
 dm_ui_touch(0,.25f,.75f);
 dm_ui_touch(2,.25f,.75f);
 assert(atomic_load(&g_ut_phase)==2 && !(atomic_load(&g_ut_xy)>>32));
 dm_ui_touch(3,0,0);
 g_nmod=1;strcpy(g_mod[0].name,"main");g_mod[0].base=calloc(1,0x3000000);
 *(int32_t*)(g_mod[0].base+0x211da38)=1920;*(int32_t*)(g_mod[0].base+0x211da3c)=1080;
 uint64_t root=widget("PanelManager",0,0,1920,1080);
 *(uint64_t*)(g_mod[0].base+0x2f05458)=root;
 panel=widget("TouchGG_Modal",400,200,1100,700);
 close_widget=widget("TouchGG_Back",1450,110,90,80);
 *(uint64_t*)(panel+0x58)=(uint64_t)&close_widget;*(uint64_t*)(panel+0x60)=1;
 *(uint64_t*)(root+0x58)=(uint64_t)&panel;*(uint64_t*)(root+0x60)=1;
 assert(!hit(panel,1480ull|(140ull<<32)));
 assert(options_close_at(root,1480,140)==close_widget);
 char classification[80];assert(ui_classify(&g_mod[0],root,1480,140,classification,sizeof classification)==0);
 int x=1480,y=140;assert(ui_snap(&g_mod[0],root,&x,&y)==1);assert(x==1480&&y==140);assert(!strcmp(g_click_name,"TouchGG_Back"));
 ui_send_mouse(&g_mod[0],root,ui_hash("LeftMouseButtonDown"),x,y);
 ui_send_mouse(&g_mod[0],root,ui_hash("LeftMouseButtonUp"),x,y);
 assert(releases==1&&forwarded==0);
 assert(!options_close_at(root,1430,140));
 *(uint8_t*)(close_widget+0x50)=0;assert(!options_close_at(root,x,y));*(uint8_t*)(close_widget+0x50)=1;
 *(uint8_t*)(close_widget+0x51)=0;assert(!options_close_at(root,x,y));*(uint8_t*)(close_widget+0x51)=1;
 active=0;assert(!options_close_at(root,x,y));active=1;
 dm_cursor_set_screen(.25f,.25f,1,1);assert(atomic_load(&g_req));atomic_store(&g_up_hold,1);
 assert(dm_ui_focus_widget_now(close_widget));assert(focus_moves==1&&forwarded==0);
 assert(!atomic_load(&g_req)&&!atomic_load(&g_up_hold)); // never pin the physical controller or gate its next Confirm
 uint64_t detached=widget("Detached",0,0,20,20);assert(!dm_ui_focus_widget_now(detached));assert(focus_moves==1);
 active=0;cloud_active=1;
 *(const char**)(panel+8)="TouchCS_Modal";*(const char**)(close_widget+8)="TouchCS_Back";
 assert(ui_classify(&g_mod[0],root,x,y,classification,sizeof classification)==0);
 assert(!strcmp(classification,"TouchCS_Back"));
 assert(ui_snap(&g_mod[0],root,&x,&y)==1&&!strcmp(g_click_name,"TouchCS_Back"));
 ui_send_mouse(&g_mod[0],root,ui_hash("LeftMouseButtonDown"),x,y);
 ui_send_mouse(&g_mod[0],root,ui_hash("LeftMouseButtonUp"),x,y);
 assert(cloud_releases==1&&releases==1&&forwarded==0);
 ui_send_mouse(&g_mod[0],root,ui_hash("LeftMouseButtonDown"),x,y);
 ui_send_mouse(&g_mod[0],root,ui_hash("LeftMouseButtonUp"),x-150,y);
 assert(cloud_releases==1&&forwarded==0);
 puts("cloud and growth mobile headers: native hit, snap, press/release and hidden/disabled guards passed");
 return 0;
}
