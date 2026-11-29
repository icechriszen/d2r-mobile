#pragma once
#include "dm_growth_native.h"
#include "dm_growth_store.h"
#define GG_UI_ACTIONS 14
#define GG_UI_TEXT 12288
#define GG_UI_MAX_DEPTH 16
enum { GG_UI_CLOSED,GG_UI_HOME,GG_UI_GOALS,GG_UI_CATALOG,GG_UI_DETAIL,GG_UI_MATERIALS,GG_UI_RECIPE,GG_UI_OBTAIN,GG_UI_ROUTES,GG_UI_ROUTE,GG_UI_REMINDERS,GG_UI_SYNC,GG_UI_CONFIRM,GG_UI_ORDER,GG_UI_RECIPE_DETAIL,GG_UI_STAGE,GG_UI_MATERIAL_ITEM };
typedef struct {char action[64],label[512];int enabled,image;} gg_ui_button;
typedef struct {int page,depth,count,selection,columns,image;unsigned generation;char title[160],status[1024],left[GG_UI_TEXT],right[GG_UI_TEXT];gg_ui_button buttons[GG_UI_ACTIONS];} gg_ui_view;
void dm_growth_ui_open(void);
void dm_growth_ui_close(void);
int dm_growth_ui_active(void);
/* 1 = press, 2 = release, 0 = hover. Captures only the native close widget. */
int dm_growth_ui_close_pointer(int phase,int hit);
void dm_growth_ui_tick(void);
void dm_growth_ui_action(const char *action);
void dm_growth_ui_select(int direction);
const gg_ui_view *dm_growth_ui_view(void);
const char *dm_growth_ui_status_text(void);
const char *dm_growth_ui_notice(void);
void dm_growth_ui_attach(gg_store *store,const gg_live *live);
/* Platform integration: main-thread translation / original-panel navigation. */
const char *dm_growth_text(const char *key);
void dm_growth_ui_sync(void);
enum gg_sync_availability { GG_SYNC_DISCONNECTED, GG_SYNC_READY, GG_SYNC_BUSY };
enum gg_sync_availability dm_growth_sync_availability(void);
void dm_growth_open_points(int attributes);
void dm_growth_open_inventory(int cube);
/* Platform identity is independent of input mode and external-display layout. */
enum {GG_PLATFORM_MAC,GG_PLATFORM_IOS,GG_PLATFORM_ANDROID};
void dm_growth_set_display(int platform,int external,int width,int height);
int dm_growth_mobile_layout(void);
/* Native presenter and input adapter. */
void dm_growth_ui_pump(uint64_t root);
uint64_t dm_growth_ui_modal(uint64_t root);
uint64_t dm_growth_ui_filter(uint64_t keys,int32_t *lx,int32_t *ly,int32_t *rx,int32_t *ry);
int dm_growth_ui_key(int key,int down);
void dm_growth_ui_scroll(int notches);
void dm_growth_ui_on_message(const char *category,const char *action,const char *argument);
void dm_growth_ui_mode_leave(void);
int dm_growth_ui_ready(void);

typedef struct {int active,skill_enabled,stat_enabled,next_skill,next_stat,targets[GG_MAX_SKILLS],learned[GG_MAX_SKILLS],bonuses[GG_MAX_SKILLS];char summary[1024],attribute_summary[1024],attribute_budget[384],stats[4][384];} gg_points_view;
void dm_growth_points_view(gg_points_view *out);
int dm_growth_points_toggle(int attributes);
void dm_growth_skill_detail(int skill,char *out,size_t capacity);
void dm_growth_attribute_detail(int attribute,char *out,size_t capacity);
/* Native template controls: one-shot input; pointer IDs 1 toggle / 2 locate. */
uint64_t dm_growth_points_hit(uint64_t root,int x,int y);
int dm_growth_points_pointer(int phase,int hit);
int dm_growth_points_key(int key,int down);

const char *dm_growth_item_description(int item);
