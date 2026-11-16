#include "../../host/dm_growth_ui.c"
#include <assert.h>
static uint32_t generation=7;
module_t g_mod[MAX_MOD];int g_nmod=1;
uint32_t dm_ui_gen(void){return generation;}
int dm_growth_ui_active(void){return 0;}
static void tabs_test(void){
 uint64_t widgets[7][192]={0},children[3],links[3];int ids[3]={40,38,36};
 strcpy(g_mod[0].name,"main");g_mod[0].base=(uint8_t*)0x10000000;
 for(int i=0;i<3;i++){
  uint64_t *tab=widgets[1+i],*button=widgets[4+i];children[i]=(uint64_t)tab;links[i]=(uint64_t)button;
  tab[1]=(uint64_t)(i==0?"Tab0":i==1?"Tab1":"Tab2");tab[0x58/8]=(uint64_t)&links[i];tab[0x60/8]=1;
  ((uint8_t*)tab)[0x50]=i==0;
  button[0]=0x10000000+DM_VT_BUTTON;button[0x558/8]=0xc50d69aa61850d12ull;button[0x568/8]=(uint64_t)&ids[i];((uint8_t*)button)[0x50]=1;
 }
 widgets[0][0x58/8]=(uint64_t)children;widgets[0][0x60/8]=3;uint64_t panel=(uint64_t)widgets[0];
 assert(skill_tab(panel,36)==2);assert(skill_tab(panel,40)==0);assert(skill_tab(panel,38)==1);assert(skill_tab(panel,999)==-1);
 assert(!skill_button((uint64_t)widgets[3],36,0,1));((uint8_t*)widgets[3])[0x50]=1;
 assert(skill_button((uint64_t)widgets[3],36,0,1)==(uint64_t)widgets[6]);
}
static void image_art_test(void){
 unsigned char widget[0x200]={0},original[sizeof widget];uint64_t w=(uint64_t)widget;
 *(uint64_t*)widget=0x10000000+DM_VT_IMAGE;*(const char**)(widget+8)="TouchGG_GoalImage0";
 dm_growth_art style={.tint={0.3f,0.4f,0.5f,0.6f},.range={0,0.5f,0,0.5f,0,0.5f},.hsv={-0.4f,0.2f,0.1f,0},.advanced=1};
 image_art_apply(w,&style);assert(!memcmp(widget+0x9c,style.tint,sizeof style.tint));assert(widget[0xbd]==1);assert(!memcmp(widget+0xc0,style.range,sizeof style.range));assert(!memcmp(widget+0xd8,style.hsv,sizeof style.hsv));
 dm_growth_art normal={.tint={1,1,1,1}};image_art_apply(w,&normal);assert(!widget[0xbd]);assert(!memcmp(widget+0x9c,normal.tint,sizeof normal.tint));assert(!memcmp(widget+0xc0,normal.range,sizeof normal.range));assert(!memcmp(widget+0xd8,normal.hsv,sizeof normal.hsv));
 *(const char**)(widget+8)="InventoryItem";memcpy(original,widget,sizeof widget);image_art_apply(w,&style);assert(!memcmp(original,widget,sizeof widget));
 *(const char**)(widget+8)="TouchGG_Label0";*(uint64_t*)widget=0x10000000+DM_VT_TEXT;memcpy(original,widget,sizeof widget);image_art_apply(w,&style);assert(!memcmp(original,widget,sizeof widget));
}
static void touch_confirmation_test(void){
 unsigned char widget[0x100]={0};
 uint64_t frame=(uint64_t)widget;
 *(const char**)(widget+8)="TouchGG_Selection";
 ui_show_ours(frame,guide_selection_mode(GG_UI_CONFIRM,1,0));
 assert(widget[0x50]&&!widget[0x51]); /* visible; tap reaches Cancel */
 ui_show_ours(frame,guide_selection_mode(GG_UI_GOALS,1,0));
 assert(!widget[0x50]&&!widget[0x51]);
 assert(!guide_selection_mode(GG_UI_CONFIRM,0,0));
 assert(guide_selection_mode(GG_UI_GOALS,1,1)==1);
 assert(guide_selection_mode(GG_UI_CONFIRM,0,1)==1);
 puts("PASS: handheld touch confirmation has a non-interactive default frame; directional and desktop modes preserved");
}
static void scroll_test(void){
 int bookmarks[GG_UI_MAX_DEPTH+1]={0};
 assert(guide_scroll_bookmark(bookmarks,1,2,87)==0);     /* goals -> Lore */
 assert(guide_scroll_bookmark(bookmarks,2,3,590)==0);    /* confirm starts at top */
 assert(guide_scroll_bookmark(bookmarks,3,2,140)==590);  /* back to Lore */
 assert(guide_scroll_bookmark(bookmarks,2,1,590)==87);   /* back to the list */
 assert(guide_scroll_bookmark(bookmarks,1,2,93)==0);     /* Smoke is a new entry */
 guide_scroll_motion m={0};
 assert(guide_scroll_step(&m,0,145,185)==-1);
 assert(guide_scroll_step(&m,120,145,185)==-1);
 assert(guide_scroll_step(&m,240,145,185)==0);           /* no reverse notch */
 m=(guide_scroll_motion){0};
 assert(guide_scroll_step(&m,240,0,20)==1);
 assert(guide_scroll_step(&m,240,0,20)==0);              /* native edge */
 m=(guide_scroll_motion){0};
 assert(guide_scroll_step(&m,380,100,350)==1);
 assert(guide_scroll_step(&m,260,100,350)==0);           /* selected row visible */
 puts("PASS: independent item scroll, nested return, discrete wheel overshoot and boundary stop");
}

static void marker_layout_changed(uint64_t widget){(void)widget;}

static void stat_locate_test(void){
    uint64_t panel[32]={0},layer[32]={0},edges[4][32]={0},buttons[4][32]={0};
    uint64_t root_children[5]={(uint64_t)layer},native_buttons[4],vt[3]={0,0,(uint64_t)marker_layout_changed};
    const char *names[]={"TouchGG_StatFrameTop","TouchGG_StatFrameBottom","TouchGG_StatFrameLeft","TouchGG_StatFrameRight"};
    panel[0x58/8]=(uint64_t)root_children;panel[0x60/8]=5;
    layer[1]=(uint64_t)"LevelUpInfo";layer[0x58/8]=(uint64_t)native_buttons;layer[0x60/8]=4;
    ((int32_t*)layer)[0x70/4]=11;
    gg_points_view view={.active=1,.stat_enabled=1};
    for(int i=0;i<4;i++){
        root_children[i+1]=(uint64_t)edges[i];edges[i][0]=(uint64_t)vt;edges[i][1]=(uint64_t)names[i];
        native_buttons[i]=(uint64_t)buttons[i];buttons[i][1]=(uint64_t)stat_buttons[i];
        ((uint8_t*)buttons[i])[0x50]=((uint8_t*)buttons[i])[0x51]=1;
        int32_t *xy=(int32_t*)((uint8_t*)buttons[i]+0x70);
        xy[0]=512;xy[1]=333+57*i;xy[2]=106;xy[3]=104;
    }
    for(int i=0;i<4;i++){
        view.next_stat=i;stat_highlight((uint64_t)panel,&view);
        dm_growth_points_pointer(1,0);dm_growth_points_pointer(2,0);
        stat_highlight((uint64_t)panel,&view);
        for(int e=0;e<4;e++){
            assert(((uint8_t*)edges[e])[0x50]&&!((uint8_t*)edges[e])[0x51]);
            const int32_t *b=(const int32_t*)((uint8_t*)edges[e]+0x70);
            int x=523,y=333+57*i;
            assert(b[2]>0&&b[3]>0);
            assert(b[0]+b[2]<=x||b[0]>=x+106||b[1]+b[3]<=y||b[1]>=y+104);
        }
    }
    view.next_stat=-1;stat_highlight((uint64_t)panel,&view);
    for(int e=0;e<4;e++)assert(!((uint8_t*)edges[e])[0x50]);
    view.next_stat=1;view.stat_enabled=0;stat_highlight((uint64_t)panel,&view);
    for(int e=0;e<4;e++)assert(!((uint8_t*)edges[e])[0x50]);
    puts("PASS: all four stat recommendations retain their border after input release and movement; hidden when disabled or out of points");
}

int main(void){
 stat_locate_test();
 tabs_test();image_art_test();scroll_test();touch_confirmation_test();
 atomic_store(&points_scope,1);atomic_store(&points_generation,7);
 assert(dm_growth_points_pointer(1,1));assert(dm_growth_points_pointer(2,1));assert(atomic_exchange(&points_event,0)==((7ull<<32)|0x101));
 assert(!dm_growth_points_pointer(2,1));assert(!atomic_load(&points_event));
 assert(dm_growth_points_pointer(1,1));assert(dm_growth_points_pointer(2,0));assert(!atomic_load(&points_event));
 assert(dm_growth_points_pointer(1,1));generation=8;assert(dm_growth_points_pointer(2,1));assert(!atomic_load(&points_event));generation=7;
 assert(dm_growth_points_pointer(1,1));atomic_store(&points_scope,2);assert(dm_growth_points_pointer(2,1));assert(!atomic_load(&points_event));atomic_store(&points_scope,1);
 assert(dm_growth_points_key('T',1));assert(atomic_exchange(&points_event,0));assert(dm_growth_points_key('T',1));assert(!atomic_load(&points_event));assert(dm_growth_points_key('T',0));
 int32_t x=0,y=0,rx=0,ry=0;
 assert(!dm_growth_ui_filter(DM_BTN_A|DM_BTN_Y,&x,&y,&rx,&ry));assert(!dm_growth_ui_filter(0,&x,&y,&rx,&ry));
 assert(!dm_growth_ui_filter(DM_BTN_X|DM_BTN_A,&x,&y,&rx,&ry));assert(atomic_exchange(&points_event,0));
 assert(!dm_growth_ui_filter(DM_BTN_X,&x,&y,&rx,&ry));assert(!atomic_load(&points_event));atomic_store(&points_scope,0);
 assert(!dm_growth_ui_filter(DM_BTN_X,&x,&y,&rx,&ry));assert(!dm_growth_ui_filter(0,&x,&y,&rx,&ry));
 assert(dm_growth_ui_filter(DM_BTN_X,&x,&y,&rx,&ry)==DM_BTN_X);
 atomic_store(&points_scope,2);atomic_store(&points_event,0);dm_growth_ui_filter(0,&x,&y,&rx,&ry);
 assert(dm_growth_ui_filter(DM_BTN_RS,&x,&y,&rx,&ry)==DM_BTN_RS);assert(!atomic_load(&points_event));
 dm_growth_ui_filter(0,&x,&y,&rx,&ry);assert(!dm_growth_ui_filter(DM_BTN_LS|DM_BTN_A|DM_BTN_Y|DM_BTN_RS,&x,&y,&rx,&ry));assert((atomic_exchange(&points_event,0)&255)==2);
 assert(!dm_growth_ui_filter(DM_BTN_A|DM_BTN_Y|DM_BTN_RS,&x,&y,&rx,&ry));dm_growth_ui_filter(0,&x,&y,&rx,&ry);assert(dm_growth_ui_filter(DM_BTN_A|DM_BTN_RS,&x,&y,&rx,&ry)==(DM_BTN_A|DM_BTN_RS));
 puts("PASS: native template click/release, stale generation, page switch, keyboard repeat and held controller release");return 0;
}
