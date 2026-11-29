#include "../dm_growth_ui.h"
#include "../../sync/dm_sync.h"
#include "../generated/catalog.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static const cJSON *get(const cJSON *v,const char *k){return cJSON_GetObjectItemCaseSensitive(v,k);}
static int has(const char *action,int enabled){const gg_ui_view *v=dm_growth_ui_view();for(int i=0;i<v->count;i++)if(!strcmp(v->buttons[i].action,action))return v->buttons[i].enabled==enabled;return 0;}
static void act(const char *s){dm_growth_ui_action(s);}
static double fake_time;double dm_growth_ui_now(void){return fake_time;}
static int remote_goals(void *ctx,const char *method,const char *path,const cJSON *body,cJSON **reply){
 (void)path;(void)body;assert(!strcmp(method,"GET"));*reply=cJSON_CreateObject();cJSON_AddNumberToObject(*reply,"schema",1);cJSON_AddNumberToObject(*reply,"catalog",1);cJSON_AddStringToObject(*reply,"game",DS_GAME);
 cJSON *head=cJSON_AddObjectToObject(*reply,"head");cJSON_AddStringToObject(head,"id","11111111111111111111111111111111");cJSON_AddItemToObject(head,"document",cJSON_Duplicate(ctx,1));cJSON_AddArrayToObject(*reply,"conflicts");return 200;
}
int main(void){
 char path[]="/private/tmp/d2r-guide-ui-XXXXXX";assert(mkdtemp(path));cJSON *d=gg_document_new("Hero",1,3,0);assert(d);gg_store *store=gg_store_open(path,d);assert(store);
 gg_live live={.character={.valid=1,.class_id=1,.mode=3,.level=18}};dm_growth_ui_attach(store,&live);dm_growth_ui_open();
 dm_growth_set_display(GG_PLATFORM_IOS,0,852,393);assert(dm_growth_mobile_layout());
 dm_growth_set_display(GG_PLATFORM_ANDROID,0,915,412);assert(dm_growth_mobile_layout());
 dm_growth_set_display(GG_PLATFORM_ANDROID,1,1920,1080);assert(!dm_growth_mobile_layout());
 assert(dm_growth_ui_view()->page==GG_UI_HOME);
 act("routes");assert(!dm_growth_ui_close_pointer(2,1));assert(dm_growth_ui_view()->page==GG_UI_ROUTES);
 assert(dm_growth_ui_close_pointer(1,1));assert(dm_growth_ui_close_pointer(2,0));assert(dm_growth_ui_view()->page==GG_UI_ROUTES);
 assert(dm_growth_ui_close_pointer(1,1));act("route:sorceress-fire-orb");assert(dm_growth_ui_close_pointer(2,1));assert(dm_growth_ui_view()->page==GG_UI_ROUTE);
 assert(dm_growth_ui_close_pointer(1,1));assert(dm_growth_ui_close_pointer(2,1));assert(dm_growth_ui_view()->page==GG_UI_ROUTES);
 assert(!dm_growth_ui_close_pointer(2,1));assert(dm_growth_ui_view()->page==GG_UI_ROUTES);act("back");

 dm_growth_set_display(GG_PLATFORM_MAC,0,1280,720);assert(!dm_growth_mobile_layout());
 act("routes");act("route:warlock-demons");assert(has("adopt",0));act("adopt");assert(dm_growth_ui_view()->page==GG_UI_ROUTE);
 act("back");act("route:sorceress-fire-orb");assert(has("adopt",1));act("adopt");assert(dm_growth_ui_view()->page==GG_UI_CONFIRM);assert(!strcmp(dm_growth_ui_view()->buttons[dm_growth_ui_view()->selection].action,"back"));
 act("back");cJSON *v=gg_store_view(store);assert(cJSON_IsNull(get(get(v,"document"),"route")));cJSON_Delete(v);
 act("adopt");act("confirm");v=gg_store_view(store);assert(!strcmp(get(get(v,"document"),"route")->valuestring,"sorceress-fire-orb"));assert(cJSON_GetArraySize(get(get(v,"document"),"goals"))==7);cJSON_Delete(v);
 /* Templates read hard/base points and remain local presentation preferences. */
 memcpy(live.skills,gg_skills,sizeof gg_skills);live.skill_count=GG_SKILL_COUNT;live.character.level=2;live.character.skill_points=1;live.character.stat_points=5;live.character.base_known=1;
 int base_stats[]={10,25,10,35};memcpy(live.character.base_stats,base_stats,sizeof base_stats);memcpy(live.character.total_stats,base_stats,sizeof base_stats);
 for(int k=0;k<GG_MAX_SKILLS;k++)live.character.add_block[k]=-1;
 live.skill_bonus[36]=1;dm_growth_ui_attach(store,&live);gg_points_view points;dm_growth_points_view(&points);
 assert(points.active&&points.next_skill==36&&points.next_stat==0);assert(points.skill_enabled&&points.stat_enabled&&points.learned[36]==0&&points.bonuses[36]==1);
 char detail[1024];dm_growth_skill_detail(36,detail,sizeof detail);assert(strstr(detail,"dmGrowthCanAllocate"));
 dm_growth_skill_detail(47,detail,sizeof detail);assert(strstr(detail,"dmGrowthLevelLocked"));
 assert(!dm_growth_points_toggle(0));dm_growth_points_view(&points);assert(!points.skill_enabled&&points.stat_enabled);
 assert(!dm_growth_points_toggle(1));dm_growth_points_view(&points);assert(!points.skill_enabled&&!points.stat_enabled);
 assert(!dm_growth_points_toggle(0));assert(!dm_growth_points_toggle(1));
 live.character.level=12;dm_growth_ui_attach(store,&live);dm_growth_skill_detail(47,detail,sizeof detail);assert(strstr(detail,"dmGrowthPrerequisiteLocked")&&strstr(detail,"skillname36"));
 live.character.skill_points=0;dm_growth_ui_attach(store,&live);dm_growth_points_view(&points);assert(points.next_skill==-1);dm_growth_skill_detail(36,detail,sizeof detail);assert(strstr(detail,"dmGrowthNoPoints"));
 live.character.stat_points=0;dm_growth_ui_attach(store,&live);dm_growth_points_view(&points);assert(points.next_stat==-1);
 for(int i=0;i<4;i++){dm_growth_attribute_detail(i,detail,sizeof detail);assert(*detail);}
 live.character.level=18;dm_growth_ui_attach(store,&live);
 act("order");assert(strstr(dm_growth_ui_view()->left,"dmGrowthLevelOnly"));assert(has("next",1));act("next");assert(has("prev",1));act("back");
 act("back");act("back");act("goals");act("item:stealth");act("remove");assert(dm_growth_ui_view()->selection==0);
 v=gg_store_view(store);cJSON *changed=cJSON_Duplicate(get(v,"document"),1);cJSON_SetNumberValue(cJSON_GetObjectItemCaseSensitive(changed,"stage"),2);assert(!gg_store_edit(store,changed,(uint64_t)get(v,"generation")->valuedouble));cJSON_Delete(v);cJSON_Delete(changed);
 act("confirm");v=gg_store_view(store);assert(cJSON_GetArraySize(get(get(v,"document"),"goals"))==7);cJSON_Delete(v);assert(dm_growth_ui_view()->page==GG_UI_DETAIL);
 act("remove");act("confirm");v=gg_store_view(store);assert(cJSON_GetArraySize(get(get(v,"document"),"goals"))==6);cJSON_Delete(v);act("confirm");v=gg_store_view(store);assert(cJSON_GetArraySize(get(get(v,"document"),"goals"))==6);cJSON_Delete(v);
 act("back");assert(dm_growth_ui_view()->page==GG_UI_GOALS);act("back");assert(dm_growth_ui_view()->page==GG_UI_HOME);act("back");assert(!dm_growth_ui_active());
 dm_growth_ui_open();act("goals");act("item:vipermagi");act("materials");assert(dm_growth_ui_view()->page==GG_UI_MATERIAL_ITEM);assert(strstr(dm_growth_ui_view()->left,"dmGrowthNoRuneRecipe"));assert(has("obtain",1));act("back");act("back");
 act("catalog");act("item:stealth");act("materials");assert(strstr(dm_growth_ui_view()->left,"dmGrowthTrackMaterials"));assert(has("add",1));
 dm_growth_set_display(GG_PLATFORM_IOS,1,1920,1080);assert(dm_growth_ui_view()->page==GG_UI_MATERIAL_ITEM);assert(!dm_growth_mobile_layout());
 dm_growth_ui_close();
 dm_growth_ui_attach(NULL,NULL);dm_growth_points_view(&points);assert(!points.active);dm_growth_skill_detail(36,detail,sizeof detail);assert(!*detail);dm_growth_ui_tick();gg_store_close(store);cJSON_Delete(d);assert(!ds_remove(path));
 char notice_path[]="/private/tmp/d2r-guide-notice-XXXXXX";assert(mkdtemp(notice_path));d=gg_document_new("Notice",1,3,0);store=gg_store_open(notice_path,d);assert(store);dm_growth_ui_attach(store,&live);dm_growth_ui_tick();assert(!*dm_growth_ui_notice());
 cJSON_SetNumberValue(cJSON_GetObjectItemCaseSensitive(d,"stage"),2);fake_time=100;assert(!gg_store_sync(store,remote_goals,d));dm_growth_ui_tick();assert(!strcmp(dm_growth_ui_notice(),"dmGrowthCloudUpdated"));assert(!dm_growth_ui_active());
 fake_time=104.99;assert(*dm_growth_ui_notice());fake_time=105;assert(!*dm_growth_ui_notice());assert(!gg_store_sync(store,remote_goals,d));dm_growth_ui_tick();assert(!*dm_growth_ui_notice());
 dm_growth_ui_attach(NULL,NULL);dm_growth_ui_tick();gg_store_close(store);cJSON_Delete(d);assert(!ds_remove(notice_path));puts("PASS: nested navigation, class restrictions, cancel default, stale confirmation, stable goal IDs and duplicate activation");return 0;
}
