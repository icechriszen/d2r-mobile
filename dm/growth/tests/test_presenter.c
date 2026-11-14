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
int main(void){
 tabs_test();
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
