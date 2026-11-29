/* Main-thread page state. Background sync only updates gg_store's locked snapshots. */
#include "dm_growth_ui.h"
#include "generated/catalog.h"
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
static gg_store *store;static gg_live live;static gg_ui_view view;
static _Atomic int active;
#ifdef __ANDROID__
static _Atomic int display_platform=GG_PLATFORM_ANDROID;
#elif defined(__APPLE__)
#include <TargetConditionals.h>
static _Atomic int display_platform=TARGET_OS_IPHONE?GG_PLATFORM_IOS:GG_PLATFORM_MAC;
#else
static _Atomic int display_platform=GG_PLATFORM_MAC;
#endif
static _Atomic int display_external,display_width,display_height;
void dm_growth_set_display(int platform,int external,int width,int height){
 if(platform<0||platform>GG_PLATFORM_ANDROID||width<1||height<1)return;
 atomic_store(&display_platform,platform);atomic_store(&display_external,!!external);atomic_store(&display_width,width);atomic_store(&display_height,height);
}
int dm_growth_mobile_layout(void){return atomic_load(&display_platform)!=GG_PLATFORM_MAC&&!atomic_load(&display_external);}

static int page,selected_item=-1,selected_route=-1,selected_recipe=-1,offset,depth;
static struct {int page,selection,offset,item,route;} stack[GG_UI_MAX_DEPTH];
static char confirm_action[64],confirm_head[33];static uint64_t confirm_generation;static cJSON *confirm_document;
static cJSON *state;static unsigned version=1;
static int plan_changed;
static uint64_t state_generation;static char notice_event[192],notice_key[64];static double notice_until;
__attribute__((weak)) double dm_growth_ui_now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}

__attribute__((weak)) const char *dm_growth_text(const char *key){return key;}
__attribute__((weak)) void dm_growth_ui_sync(void){}
__attribute__((weak)) enum gg_sync_availability dm_growth_sync_availability(void){return GG_SYNC_READY;}
__attribute__((weak)) const char *dm_growth_item_description(int item){(void)item;return "";}
__attribute__((weak)) void dm_growth_open_points(int attributes){(void)attributes;}
__attribute__((weak)) void dm_growth_open_inventory(int cube){(void)cube;}
static const cJSON *get(const cJSON *v,const char *k){return cJSON_GetObjectItemCaseSensitive(v,k);}
static const char *str(const cJSON *v,const char *k){const cJSON *j=get(v,k);return cJSON_IsString(j)?j->valuestring:"";}
static int eq(const char *a,const char *b){return !strcmp(a,b);}
static void put(cJSON *o,const char *k,cJSON *v){cJSON_DeleteItemFromObjectCaseSensitive(o,k);cJSON_AddItemToObject(o,k,v);}
static const char *tr(const char *key){return dm_growth_text(key);}
static void line(char *out,size_t cap,const char *fmt,...){size_t n=strlen(out);if(n>=cap)return;va_list ap;va_start(ap,fmt);vsnprintf(out+n,cap-n,fmt,ap);va_end(ap);}
#define LINE(...) line(view.left,sizeof view.left,__VA_ARGS__)
static int item_id(const char *id){for(size_t i=0;i<GG_ITEM_COUNT;i++)if(eq(id,gg_items[i].id))return (int)i;return -1;}
static int route_id(const char *id){for(size_t i=0;i<GG_ROUTE_COUNT;i++)if(eq(id,gg_routes[i].id))return (int)i;return -1;}
static const char *stage_key(int stage){const char *keys[]={"dmGrowthStageEarly","dmGrowthStageNormal","dmGrowthStageNightmare","dmGrowthStageHell"};return keys[stage>=0&&stage<4?stage:0];}
static void time_summary(char *out,size_t cap,const cJSON *value){
 if(!cJSON_IsNumber(value)||value->valuedouble<0||value->valuedouble>4102444800000.0)return;
 time_t seconds=(time_t)(value->valuedouble/1000);struct tm utc;char time[40];if(!gmtime_r(&seconds,&utc)||!strftime(time,sizeof time,"%Y-%m-%d %H:%M UTC",&utc))return;line(out,cap,"%s\n",time);
}
static void revision_summary(char *out,size_t cap,const cJSON *revision){
 const char *device=str(get(revision,"device"),"name");if(*device)line(out,cap,"%.100s\n",device);time_summary(out,cap,get(revision,"createdAt"));
}
static void plan_summary(char *out,size_t cap,const cJSON *d){
 int route=route_id(str(d,"route"));line(out,cap,"%s\n%s\n",route>=0?tr(gg_routes[route].name):tr("dmGrowthNoRoute"),tr(stage_key(get(d,"stage")?get(d,"stage")->valueint:0)));
 const cJSON *list=get(d,"goals");int n=0;for(const cJSON *g=list?list->child:NULL;g;g=g->next){int item=item_id(str(g,"id"));if(item>=0)line(out,cap,"%d. %s%s\n",++n,cJSON_IsTrue(get(g,"done"))?"✓ ":"",tr(gg_items[item].name));}
}
static const cJSON *document(void){return get(state,"document");}
static const cJSON *goal(int item){if(item<0)return NULL;const cJSON *goals=get(document(),"goals");for(const cJSON *g=goals?goals->child:NULL;g;g=g->next)if(eq(str(g,"id"),gg_items[item].id))return g;return NULL;}
static void button(const char *action,const char *label,int enabled){if(view.count>=GG_UI_ACTIONS)return;gg_ui_button *b=&view.buttons[view.count++];snprintf(b->action,sizeof b->action,"%s",action);snprintf(b->label,sizeof b->label,"%s",label);b->enabled=enabled;b->image=!strncmp(action,"item:",5)?item_id(action+5):!strncmp(action,"materials-item:",15)?item_id(action+15):-1;}
static void named(const char *action,const char *key,int enabled){button(action,tr(key),enabled);}
static void title(const char *key){snprintf(view.title,sizeof view.title,"%s",tr(key));}
static const char *status_key(void){
 const char *s=str(state,"status");if(eq(s,"synced"))return "dmGrowthSynced";if(eq(s,"conflict"))return "dmGrowthConflict";if(eq(s,"offline"))return "dmGrowthOffline";if(eq(s,"unauthorized"))return "dmGrowthUnauthorized";if(eq(s,"unsupported"))return "dmGrowthUnsupported";if(eq(s,"incompatible"))return "dmGrowthIncompatible";return "dmGrowthLocal";
}
const char *dm_growth_ui_status_text(void){return tr(gg_catalog_ready()?status_key():"dmGrowthIncompatible");}
const char *dm_growth_ui_notice(void){return dm_growth_ui_now()<notice_until?tr(notice_key):"";}
static void read_state(void){
 uint64_t generation=gg_store_generation(store);if(generation==state_generation)return;
 cJSON *next=store?gg_store_view(store):NULL;
 if(page==GG_UI_SYNC&&state&&cJSON_IsTrue(get(state,"paused"))!=cJSON_IsTrue(get(next,"paused"))){
  /* The conflict comparison and the short status page share a panel but have
     different rows and scroll bounds. Reset its viewport and focus together. */
  version++;view.selection=0;
 }
 const char *status=str(next,"status"),*key=NULL;
 if(eq(status,"conflict"))key="dmGrowthConflict";
 else if(eq(status,"synced")&&state&&!cJSON_Compare(get(state,"document"),get(next,"document"),1))key="dmGrowthCloudUpdated";
 if(key){char event[192];snprintf(event,sizeof event,"%s:%s:%s",str(get(next,"document"),"profile"),str(get(next,"remote"),"id"),key);
  if(strcmp(event,notice_event)){snprintf(notice_event,sizeof notice_event,"%s",event);snprintf(notice_key,sizeof notice_key,"%s",key);notice_until=dm_growth_ui_now()+5.0;}
 }
 cJSON_Delete(state);state=next;state_generation=next?(uint64_t)get(next,"generation")->valuedouble:0;
}
static void go(int next){if(depth<GG_UI_MAX_DEPTH){stack[depth].page=page;stack[depth].selection=view.selection;stack[depth].offset=offset;stack[depth].item=selected_item;stack[depth].route=selected_route;depth++;}page=next;offset=0;view.selection=0;version++;plan_changed=0;}
static void back(void){cJSON_Delete(confirm_document);confirm_document=NULL;confirm_action[0]=0;if(depth){depth--;page=stack[depth].page;view.selection=stack[depth].selection;offset=stack[depth].offset;selected_item=stack[depth].item;selected_route=stack[depth].route;version++;}else dm_growth_ui_close();}
void dm_growth_ui_close(void){page=GG_UI_CLOSED;depth=0;atomic_store(&active,0);cJSON_Delete(confirm_document);confirm_document=NULL;version++;}
void dm_growth_ui_open(void){page=GG_UI_HOME;depth=offset=0;view.selection=0;atomic_store(&active,1);version++;plan_changed=0;read_state();dm_growth_ui_tick();}
int dm_growth_ui_active(void){return atomic_load(&active);}
void dm_growth_ui_attach(gg_store *s,const gg_live *current){if(s!=store){store=s;cJSON_Delete(state);state=NULL;state_generation=0;notice_until=0;cJSON_Delete(confirm_document);confirm_document=NULL;confirm_action[0]=0;if(active){page=GG_UI_HOME;depth=0;view.selection=0;version++;}}if(current)live=*current;else memset(&live,0,sizeof live);}
static void edit(cJSON *d){int rc=store?gg_store_edit(store,d,(uint64_t)get(state,"generation")->valuedouble):-1;cJSON_Delete(d);plan_changed = rc != 0;if(!rc)dm_growth_ui_sync();read_state();version++;}
static void ask(const char *action,cJSON *d){snprintf(confirm_action,sizeof confirm_action,"%s",action);confirm_generation=state?(uint64_t)get(state,"generation")->valuedouble:0;snprintf(confirm_head,sizeof confirm_head,"%s",str(get(state,"remote"),"id"));cJSON_Delete(confirm_document);confirm_document=d;go(GG_UI_CONFIRM);}
static int allocation(gg_allocation *a){gg_goal goals[GG_MAX_GOALS]={0};size_t n=0;const cJSON *list=get(document(),"goals");for(const cJSON *g=list?list->child:NULL;g&&n<GG_MAX_GOALS;g=g->next){int idx=item_id(str(g,"id"));if(idx<0)return 0;const gg_item_data *item=&gg_items[idx];goals[n]=(gg_goal){.key=idx,.done=cJSON_IsTrue(get(g,"done")),.rune_count=item->nr};memcpy(goals[n++].rune,item->runes,sizeof item->runes);}return gg_allocate_runes(goals,n,&live.inventory,a)==GG_OK;}
static void item_button(int idx,const char *prefix){char action[64];snprintf(action,sizeof action,"%s:%s",prefix,gg_items[idx].id);button(action,tr(gg_items[idx].name),1);}
static void rune_text(char *out,size_t n,int rune){char key[8];snprintf(key,sizeof key,"r%02d",rune+1);snprintf(out,n,"%s",tr(key));}
static void item_details(void){const gg_item_data *it=&gg_items[selected_item];view.image=selected_item;snprintf(view.title,sizeof view.title,"%s",tr(it->name));
 LINE("%s\n",tr(it->nr?"dmGrowthExampleBase":"dmGrowthUnique"));LINE(tr("dmGrowthRequirements"),it->level,it->strength,it->dexterity);LINE("\n");
 if(it->nr){LINE("%s: ",tr("dmGrowthRuneOrder"));for(int k=0;k<it->nr;k++){char name[100];rune_text(name,sizeof name,it->runes[k]);LINE("%s%s",k?" → ":"",name);}LINE("\n");LINE("%s\n",tr("dmGrowthBaseRules"));}
 const char *description=dm_growth_item_description(selected_item);if(*description)LINE("\n%s\n%s\n",tr("dmGrowthOriginalDetails"),description);
 named("materials","dmGrowthMaterials",1);named("obtain","dmGrowthObtain",1);
 const cJSON *g=goal(selected_item);if(g){named("complete",cJSON_IsTrue(get(g,"done"))?"dmGrowthReopen":"dmGrowthComplete",1);named("up","dmGrowthPriorityUp",1);named("down","dmGrowthPriorityDown",1);named("remove","dmGrowthRemove",1);}else named("add","dmGrowthAdd",store&&cJSON_GetArraySize(get(document(),"goals"))<GG_MAX_GOALS);
}
void dm_growth_ui_tick(void){
 read_state();int selection=view.selection;memset(&view,0,sizeof view);view.selection=selection;view.page=page;view.depth=depth;view.generation=version;view.image=-1;if(!page)return;
 title("dmGrowthTitle");if(!gg_catalog_ready()){LINE("%s\n",tr("dmGrowthIncompatible"));return;}snprintf(view.status,sizeof view.status,"%s",plan_changed ? tr("dmGrowthChanged") : dm_growth_ui_status_text());
 const cJSON *d=document();int route=route_id(str(d,"route"));const cJSON *goals=get(d,"goals");int count=cJSON_GetArraySize(goals);
 switch(page){
 case GG_UI_HOME:{
  if(d)LINE("%s\n",str(get(d,"character"),"name"));else LINE("%s\n",tr("dmGrowthEnterGame"));
  LINE("%s\n",tr("dmGrowthNext"));int top=-1;for(const cJSON *g=goals?goals->child:NULL;g;g=g->next)if(!cJSON_IsTrue(get(g,"done"))){top=item_id(str(g,"id"));break;}
  if(top>=0)item_button(top,"item");else LINE("%s\n",tr("dmGrowthNoGoals"));
  named("goals","dmGrowthGoals",1);named("materials","dmGrowthMaterials",1);named("routes","dmGrowthRoutes",1);named("reminders","dmGrowthReminders",!!store);named("sync","dmGrowthGoalSync",!!store);break;}
 case GG_UI_GOALS:title("dmGrowthGoals");for(int i=offset;i<count&&i<offset+10;i++){const cJSON *g=cJSON_GetArrayItem(goals,i);int idx=item_id(str(g,"id"));if(idx>=0){char label[512],a[64];snprintf(a,sizeof a,"item:%s",gg_items[idx].id);snprintf(label,sizeof label,"%d. %s%s",i+1,cJSON_IsTrue(get(g,"done"))?"✓ ":"",tr(gg_items[idx].name));button(a,label,1);}}
  if(!count)LINE("%s\n",tr("dmGrowthNoGoals"));named("catalog","dmGrowthAdd",!!store);if(offset)named("prev","dmGrowthPrevious",1);if(offset+10<count)named("next","dmGrowthNextPage",1);break;
 case GG_UI_CATALOG:title("dmGrowthAdd");for(int i=offset;i<(int)GG_ITEM_COUNT&&i<offset+10;i++)item_button(i,"item");if(offset)named("prev","dmGrowthPrevious",1);if(offset+10<(int)GG_ITEM_COUNT)named("next","dmGrowthNextPage",1);break;
 case GG_UI_DETAIL:if(selected_item>=0)item_details();break;
 case GG_UI_MATERIALS:{title("dmGrowthMaterials");gg_allocation a;if(allocation(&a)){
  LINE("%s\n",tr(a.known?"dmGrowthInventoryComplete":"dmGrowthInventoryPartial"));LINE("%s\n",tr("dmGrowthReserved"));
  for(int i=offset;i<count&&i<offset+10;i++){const cJSON *g=cJSON_GetArrayItem(goals,i);int idx=item_id(str(g,"id"));if(idx<0||cJSON_IsTrue(get(g,"done")))continue;int assigned=0,missing=0;for(int r=0;r<GG_RUNES;r++){assigned+=a.assigned[i][r];missing+=a.missing[i][r];}
   char action[64],label[512],counts[100];snprintf(action,sizeof action,"materials-item:%s",gg_items[idx].id);if(gg_items[idx].nr)snprintf(counts,sizeof counts,tr("dmGrowthMaterialSummary"),assigned,missing);else snprintf(counts,sizeof counts,"%s",tr("dmGrowthNoRuneRecipe"));snprintf(label,sizeof label,"%s\n%s",tr(gg_items[idx].name),counts);button(action,label,1);
  }
 }named("recipe","dmGrowthRecipes",1);named("native-runes","dmGrowthNativeRunewords",live.character.valid);if(offset)named("prev","dmGrowthPrevious",1);if(offset+10<count)named("next","dmGrowthNextPage",1);break;}
 case GG_UI_MATERIAL_ITEM:{title("dmGrowthMaterials");view.image=selected_item;if(selected_item>=0)LINE("%s\n",tr(gg_items[selected_item].name));if(selected_item<0)break;if(!gg_items[selected_item].nr){LINE("%s\n",tr("dmGrowthNoRuneRecipe"));named("obtain","dmGrowthObtain",1);break;}
  const cJSON *tracked=goal(selected_item);if(!tracked){LINE("%s\n",tr("dmGrowthTrackMaterials"));named("add","dmGrowthAdd",store&&count<GG_MAX_GOALS);break;}
  if(cJSON_IsTrue(get(tracked,"done"))){LINE("%s\n",tr("dmGrowthMaterialsDone"));named("complete","dmGrowthReopen",1);break;}
  gg_allocation a;if(allocation(&a)){
  LINE("%s\n",tr(a.known?"dmGrowthInventoryComplete":"dmGrowthInventoryPartial"));for(int g=0;g<count;g++){const cJSON *goal=cJSON_GetArrayItem(goals,g);int idx=item_id(str(goal,"id"));if(idx<0||idx!=selected_item||cJSON_IsTrue(get(goal,"done")))continue;LINE("\n%s\n",tr(gg_items[idx].name));for(int r=0;r<GG_RUNES;r++)if(a.assigned[g][r]||a.missing[g][r]){char name[100];rune_text(name,sizeof name,r);LINE(tr("dmGrowthMaterialLine"),name,a.assigned[g][r],a.missing[g][r]);LINE("\n");}}
  LINE("\n%s\n",tr("dmGrowthReserved"));
 }named("recipe","dmGrowthRecipes",1);named("native-runes","dmGrowthNativeRunewords",live.character.valid);break;}
 case GG_UI_RECIPE:title("dmGrowthRecipes");LINE("%s\n",tr("dmGrowthRecipeSafety"));for(size_t i=(size_t)offset;i<GG_RECIPE_COUNT&&i<(size_t)offset+12;i++){char in[100],out[100],a[64],label[512];rune_text(in,sizeof in,gg_recipes[i].input);rune_text(out,sizeof out,gg_recipes[i].output);snprintf(a,sizeof a,"recipe:%d",gg_recipes[i].output);snprintf(label,sizeof label,"%d %s → %s",gg_recipes[i].count,in,out);button(a,label,1);}if(offset)named("prev","dmGrowthPrevious",1);if((size_t)offset+12<GG_RECIPE_COUNT)named("next","dmGrowthNextPage",1);break;
 case GG_UI_RECIPE_DETAIL:{title("dmGrowthRecipes");if(selected_recipe<0||selected_recipe>=(int)GG_RECIPE_COUNT)break;const gg_recipe *r=&gg_recipes[selected_recipe];char in[100],out[100];rune_text(in,sizeof in,r->input);rune_text(out,sizeof out,r->output);LINE("%d %s%s%s → %s\n",r->count,in,*r->gem?" + ":"",*r->gem?tr(r->gem):"",out);gg_allocation a;
  if(allocation(&a)){LINE(tr("dmGrowthRecipeFree"),a.free[r->input],r->count);LINE("\n");int gems=0;if(*r->gem){for(size_t k=0;k<GG_GEM_COUNT;k++)if(eq(gg_gem_codes[k],r->gem))for(int scope=0;scope<GG_SCOPES;scope++)if((live.inventory.covered|live.inventory.observed)&(1u<<scope))gems+=live.inventory.gem[scope][k];LINE(tr("dmGrowthRecipeGem"),tr(r->gem),gems);LINE("\n");}int enough=a.free[r->input]>=r->count&&(!*r->gem||gems>0);LINE("%s\n",tr(enough?"dmGrowthRecipeReady":"dmGrowthRecipeMissing"));}
  LINE("%s\n",tr("dmGrowthRecipeSafety"));if(live.character.valid&&live.character.mode<2)LINE("%s\n",tr("dmGrowthExpansionRequired"));named("native-cube","dmGrowthNativeCube",live.character.valid&&live.character.mode>=2);break;}
 case GG_UI_OBTAIN:{title("dmGrowthObtain");if(selected_item<0)break;view.image=selected_item;LINE("%s\n",tr(gg_items[selected_item].name));const gg_item_data *it=&gg_items[selected_item];const char *diff[]={"dmGrowthNormal","dmGrowthNightmare","dmGrowthHell"};LINE("%s\n",tr("dmGrowthSourceMethod"));
  for(int available=1;available>=0;available--){LINE("\n%s\n",tr(available?"dmGrowthReachable":"dmGrowthLaterAreas"));
   for(int difficulty=0;difficulty<3;difficulty++)if(it->nr){int reachable=live.character.valid&&difficulty<=live.character.difficulty;if(reachable!=available)continue;int printed=0;for(int r=0;r<it->nr;r++)if(gg_countess_runes[difficulty]&(1ull<<it->runes[r])){if(!printed++){LINE("%s — %s: ",tr("dmGrowthCountess"),tr(diff[difficulty]));}char name[100];rune_text(name,sizeof name,it->runes[r]);LINE("%s%s",printed>1?", ":"",name);printed++;}if(printed)LINE("\n");}
   for(size_t i=0;i<GG_SOURCE_COUNT;i++){const gg_source *s=&gg_sources[i];if(s->item!=selected_item)continue;int reachable=live.character.valid&&(s->difficulty<live.character.difficulty||(s->difficulty==live.character.difficulty&&live.character.act>=s->act));if(reachable!=available)continue;LINE("%s — %s / %s\n",tr(s->monster),tr(diff[s->difficulty]),tr(s->area));}
  }LINE("\n%s\n",tr("dmGrowthSourceCaveat"));break;}
 case GG_UI_ROUTES:title("dmGrowthRoutes");for(size_t i=0;i<GG_ROUTE_COUNT;i++){char a[64];snprintf(a,sizeof a,"route:%s",gg_routes[i].id);char label[512];snprintf(label,sizeof label,"%s",tr(gg_routes[i].name));char *sep=strstr(label,": ");if(sep){*sep='\n';memmove(sep+1,sep+2,strlen(sep+2)+1);}else if((sep=strstr(label,"："))){*sep='\n';memmove(sep+1,sep+3,strlen(sep+3)+1);}button(a,label,1);}break;
 case GG_UI_ROUTE:{if(selected_route<0)break;const gg_route_data *r=&gg_routes[selected_route];snprintf(view.title,sizeof view.title,"%s",tr(r->name));LINE("%s\n",tr("dmGrowthManual"));if(route==selected_route)LINE("%s\n",tr(stage_key(get(d,"stage")->valueint)));for(int k=0;k<r->goal_count;k++)LINE("• %s\n",tr(gg_items[r->goals[k]].name));named("adopt","dmGrowthAdopt",store&&get(get(d,"character"),"classId")->valueint==r->rule.class_id&&get(get(d,"character"),"mode")->valueint>=r->rule.required_mode);named("order","dmGrowthSkillOrder",1);named("skills","dmGrowthSkills",live.character.valid&&route==selected_route);named("attributes","dmGrowthAttributes",live.character.valid&&route==selected_route);named("stage","dmGrowthStage",store&&route==selected_route);break;}
 case GG_UI_REMINDERS:title("dmGrowthReminders");LINE("%s\n",tr("dmGrowthReminderHelp"));named("toggle-reminders",cJSON_IsTrue(get(d,"reminders"))?"dmGrowthDisableReminders":"dmGrowthEnableReminders",!!store);break;
 case GG_UI_SYNC:{
  title("dmGrowthGoalSync");
  enum gg_sync_availability network=dm_growth_sync_availability();
  const cJSON *remote=get(state,"remote");
  int paused=cJSON_IsTrue(get(state,"paused"));
  int awaiting_choice=paused&&cJSON_IsNull(get(state,"pending"));
  if(paused){
   view.columns=1;
   LINE("%s\n%s\n",tr("dmGrowthLocalPlan"),tr("dmGrowthThisDevice"));
   time_summary(view.left,sizeof view.left,get(state,"editedAt"));
   plan_summary(view.left,sizeof view.left,d);
   line(view.right,sizeof view.right,"%s\n",tr("dmGrowthCloudPlan"));
   revision_summary(view.right,sizeof view.right,remote);
   plan_summary(view.right,sizeof view.right,get(remote,"document"));
   named("use-local","dmSyncUseLocal",awaiting_choice);
   named("use-cloud","dmSyncUseCloud",awaiting_choice&&gg_document_valid(get(remote,"document")));
   named("back","dmSyncLater",1);
  }else{
   if(eq(str(state,"status"),"synced"))revision_summary(view.left,sizeof view.left,remote);
   LINE("%s\n",tr("dmGrowthSyncSeparate"));
  }
  if(network==GG_SYNC_DISCONNECTED)
   snprintf(view.status,sizeof view.status,"%s",tr("dmSyncDisconnected"));
  else if(network==GG_SYNC_BUSY&&!awaiting_choice&&!plan_changed)
   snprintf(view.status,sizeof view.status,"%s",tr("dmSyncChecking"));
  if(!awaiting_choice)
   named("sync-now",network==GG_SYNC_BUSY?"dmSyncChecking":"dmSyncSyncNow",store&&network==GG_SYNC_READY);
  break;
 }
 case GG_UI_STAGE:title("dmGrowthStage");for(int i=0;i<4;i++){char a[32];snprintf(a,sizeof a,"stage:%d",i);named(a,stage_key(i),!!store);}break;
 case GG_UI_CONFIRM:title("dmGrowthConfirm");LINE("%s\n",tr(eq(confirm_action,"adopt")?"dmGrowthConfirmAdopt":eq(confirm_action,"remove")?"dmGrowthConfirmRemove":"dmGrowthConfirmResolve"));plan_summary(view.left,sizeof view.left,confirm_document);named("back","dmSyncCancel",1);named("confirm","dmSyncConfirm",confirm_document!=NULL);break;
 case GG_UI_ORDER:{title("dmGrowthSkillOrder");int rr=selected_route>=0?selected_route:route;if(rr<0)break;const gg_route *r=&gg_routes[rr].rule;gg_skill_plan_entry entries[200];size_t n=0;
  LINE("%s\n\n",tr("dmGrowthLevelOnly"));
  if(gg_skill_timeline(r,gg_skills,GG_SKILL_COUNT,80,entries,200,&n)==GG_OK){
   for(size_t i=(size_t)offset;i<n&&i<(size_t)offset+10;i++){const gg_skill_plan_entry *e=&entries[i];const char *name="";for(size_t k=0;k<GG_SKILL_COUNT;k++)if(gg_skill_texts[k].id==e->skill)name=tr(gg_skill_texts[k].name);
    if(e->skill<0)LINE(tr("dmGrowthLevelSave"),e->level,e->rank);else LINE(tr("dmGrowthLevelPoint"),e->level,name,e->rank);LINE("\n");
   }
   if(offset)named("prev","dmGrowthPrevious",1);if((size_t)offset+10<n)named("next","dmGrowthNextPage",1);
  }LINE("\n%s\n",tr("dmGrowthManual"));break;}
 }
 if(view.selection<0)view.selection=0;if(view.selection>=view.count)view.selection=view.count?view.count-1:0;
}
const gg_ui_view *dm_growth_ui_view(void){return &view;}
void dm_growth_ui_select(int direction){if(view.count){int next=view.selection+direction;if(next<0)next=0;if(next>=view.count)next=view.count-1;view.selection=next;}}
void dm_growth_ui_action(const char *a){
 if(!a||!active)return;char action[64];snprintf(action,sizeof action,"%s",a);if(eq(action,"activate")){if(view.selection<0||view.selection>=view.count||!view.buttons[view.selection].enabled)return;snprintf(action,sizeof action,"%s",view.buttons[view.selection].action);}a=action;
 if(eq(a,"back")){back();dm_growth_ui_tick();return;}
 int offered=0;for(int i=0;i<view.count;i++)if(eq(a,view.buttons[i].action)&&view.buttons[i].enabled)offered=1;if(!offered)return;
 read_state();const cJSON *d=document();
 const struct {const char *name;int page;} pages[]={{"goals",GG_UI_GOALS},{"catalog",GG_UI_CATALOG},{"materials",GG_UI_MATERIALS},{"recipe",GG_UI_RECIPE},{"obtain",GG_UI_OBTAIN},{"routes",GG_UI_ROUTES},{"reminders",GG_UI_REMINDERS},{"sync",GG_UI_SYNC},{"order",GG_UI_ORDER},{"stage",GG_UI_STAGE}};
 for(size_t i=0;i<sizeof pages/sizeof *pages;i++)if(eq(a,pages[i].name)){int destination=pages[i].page;if(eq(a,"materials")&&page==GG_UI_DETAIL)destination=GG_UI_MATERIAL_ITEM;go(destination);goto done;}
 if(!strncmp(a,"materials-item:",15)){int idx=item_id(a+15);if(idx>=0){go(GG_UI_MATERIAL_ITEM);selected_item=idx;}}
 else if(!strncmp(a,"item:",5)){int idx=item_id(a+5);if(idx>=0){go(GG_UI_DETAIL);selected_item=idx;}}
 else if(!strncmp(a,"route:",6)){int idx=route_id(a+6);if(idx>=0){go(GG_UI_ROUTE);selected_route=idx;}}
 else if(!strncmp(a,"recipe:",7)){int rune=atoi(a+7);for(size_t i=0;i<GG_RECIPE_COUNT;i++)if(gg_recipes[i].output==rune){go(GG_UI_RECIPE_DETAIL);selected_recipe=(int)i;break;}}
 else if(eq(a,"next")||eq(a,"prev")){int step=page==GG_UI_RECIPE?12:10;offset+=eq(a,"next")?step:-step;if(offset<0)offset=0;view.selection=0;version++;}
 else if(eq(a,"sync-now")){plan_changed=0;dm_growth_ui_sync();}
 else if(eq(a,"skills")||eq(a,"attributes")){int attr=eq(a,"attributes");dm_growth_ui_close();dm_growth_open_points(attr);}
 else if(eq(a,"native-runes")||eq(a,"native-cube")){int cube=eq(a,"native-cube");dm_growth_ui_close();dm_growth_open_inventory(cube);}
 else if(eq(a,"confirm")){
  if(!state||confirm_generation!=(uint64_t)get(state,"generation")->valuedouble||!eq(confirm_head,str(get(state,"remote"),"id"))){back();plan_changed = 1;}
  else if(confirm_document){cJSON *chosen=cJSON_Duplicate(confirm_document,1);int resolving=eq(confirm_action,"resolve");back();if(resolving){int rc=gg_store_resolve(store,chosen,confirm_generation,confirm_head);cJSON_Delete(chosen);plan_changed = rc != 0;if(!rc)dm_growth_ui_sync();}else edit(chosen);}
 }
 else if(d){cJSON *next=cJSON_Duplicate(d,1),*list=cJSON_GetObjectItemCaseSensitive(next,"goals");int pos=-1;for(int i=0;i<cJSON_GetArraySize(list);i++)if(selected_item>=0&&eq(str(cJSON_GetArrayItem(list,i),"id"),gg_items[selected_item].id))pos=i;
  if(eq(a,"toggle-reminders")){put(next,"reminders",cJSON_CreateBool(!cJSON_IsTrue(get(d,"reminders"))));edit(next);}
  else if(!strncmp(a,"stage:",6)){int stage=atoi(a+6);if(stage>=0&&stage<4){put(next,"stage",cJSON_CreateNumber(stage));edit(next);back();}else cJSON_Delete(next);}
  else if(eq(a,"adopt")&&selected_route>=0){const gg_route_data *r=&gg_routes[selected_route];put(next,"route",cJSON_CreateString(r->id));if(!cJSON_GetArraySize(list))for(int i=0;i<r->goal_count;i++){cJSON *g=cJSON_CreateObject();cJSON_AddStringToObject(g,"id",gg_items[r->goals[i]].id);cJSON_AddBoolToObject(g,"done",0);cJSON_AddItemToArray(list,g);}ask("adopt",next);}
  else if(eq(a,"add")&&selected_item>=0&&pos<0){cJSON *g=cJSON_CreateObject();cJSON_AddStringToObject(g,"id",gg_items[selected_item].id);cJSON_AddBoolToObject(g,"done",0);cJSON_AddItemToArray(list,g);edit(next);}
  else if(eq(a,"remove")&&pos>=0){cJSON_DeleteItemFromArray(list,pos);ask("remove",next);}
  else if(eq(a,"complete")&&pos>=0){cJSON *g=cJSON_GetArrayItem(list,pos);put(g,"done",cJSON_CreateBool(!cJSON_IsTrue(get(g,"done"))));edit(next);}
  else if((eq(a,"up")||eq(a,"down"))&&pos>=0){int to=pos+(eq(a,"up")?-1:1);if(to>=0&&to<cJSON_GetArraySize(list)){cJSON *g=cJSON_DetachItemFromArray(list,pos);cJSON_InsertItemInArray(list,to,g);edit(next);}else cJSON_Delete(next);}
  else if(eq(a,"use-local")||eq(a,"use-cloud")){if(eq(a,"use-cloud")){cJSON_Delete(next);next=cJSON_Duplicate(get(get(state,"remote"),"document"),1);}ask("resolve",next);}
  else cJSON_Delete(next);
 }
 done:dm_growth_ui_tick();
}

void dm_growth_points_view(gg_points_view *out){
 memset(out,0,sizeof *out);out->next_skill=out->next_stat=-1;read_state();int rr=route_id(str(document(),"route"));if(rr<0||!live.character.valid)return;const gg_route *r=&gg_routes[rr].rule;if(r->class_id!=live.character.class_id)return;
 out->skill_enabled=gg_store_points_enabled(store,0);out->stat_enabled=gg_store_points_enabled(store,1);
 out->active=1;memcpy(out->learned,live.character.skills,sizeof out->learned);memcpy(out->bonuses,live.skill_bonus,sizeof out->bonuses);const int levels[]={18,35,65,80};int stage=get(document(),"stage")->valueint,max=levels[stage];if(max<live.character.level)max=live.character.level;
 if(gg_stage_targets(r,live.skills,live.skill_count,&live.character,max,out->targets)!=GG_OK)memset(out->targets,0,sizeof out->targets);
 gg_skill_advice next=gg_recommend_skill(r,live.skills,live.skill_count,&live.character);out->next_skill=next.reason==GG_OK?next.skill:-1;
 const char *name="";for(size_t i=0;i<GG_SKILL_COUNT;i++)if(gg_skill_texts[i].id==next.skill)name=tr(gg_skill_texts[i].name);
 const char *reason=next.reason==GG_NO_POINTS?"dmGrowthNoPoints":next.reason==GG_LEVEL?"dmGrowthLevelLocked":next.reason==GG_COMPLETE?"dmGrowthStageComplete":"dmGrowthAllocationLocked";
 if(next.reason==GG_OK)snprintf(out->summary,sizeof out->summary,tr("dmGrowthSkillNext"),name,next.available);
 else snprintf(out->summary,sizeof out->summary,"%s",tr(reason));
 line(out->summary,sizeof out->summary,"\n%s",tr("dmGrowthSkillLegend"));
 int required[4]={0};const cJSON *list=get(document(),"goals");for(const cJSON *g=list?list->child:NULL;g;g=g->next){int idx=item_id(str(g,"id"));if(idx>=0&&gg_items[idx].level<=max){if(gg_items[idx].strength>required[0])required[0]=gg_items[idx].strength;if(gg_items[idx].dexterity>required[1])required[1]=gg_items[idx].dexterity;}}
 gg_stat_advice stats=gg_recommend_stats(r,&live.character,required),stage_stats=gg_stage_stats(r,&live.character,required,max);
 out->next_stat=stats.reason==GG_OK?stats.next:-1;
 const char *attributes[]={"dmGrowthStrength","dmGrowthDexterity","dmGrowthVitality","dmGrowthEnergy"};
 snprintf(out->attribute_summary,sizeof out->attribute_summary,tr("dmGrowthAttributeNext"),stats.reason==GG_OK?tr(attributes[stats.next]):tr(stats.reason==GG_NO_POINTS?"dmGrowthNoPoints":"dmGrowthBaseUnknown"),live.character.stat_points);
 int skill_extra=0,stat_extra=0;if(gg_point_budget(r,live.skills,live.skill_count,&live.character,&skill_extra,&stat_extra)==GG_OK){
  line(out->summary,sizeof out->summary,"\n");line(out->summary,sizeof out->summary,tr("dmGrowthSkillBudget"),live.character.level-1,skill_extra);
  snprintf(out->attribute_budget,sizeof out->attribute_budget,tr("dmGrowthStatBudget"),5*(live.character.level-1),stat_extra,max);
 }
 for(int i=0;i<4;i++){if(!live.character.base_known)snprintf(out->stats[i],sizeof out->stats[i],"%s",tr("dmGrowthBaseUnknown"));else snprintf(out->stats[i],sizeof out->stats[i],tr("dmGrowthStatBreakdown"),tr(attributes[i]),r->base[i],live.character.base_stats[i]-r->base[i],live.character.total_stats[i]-live.character.base_stats[i],stats.required[i],stats.target[i],stage_stats.target[i]);}
}
int dm_growth_points_toggle(int attributes){
 if(!live.character.valid)return -1;int rc=gg_store_points_toggle(store,attributes);read_state();return rc;
}
void dm_growth_skill_detail(int id,char *out,size_t capacity){
 if(!out||!capacity)return;*out=0;gg_points_view v;dm_growth_points_view(&v);if(!v.active||id<0||id>=GG_MAX_SKILLS)return;
 const gg_skill *skill=NULL;const char *name="";
 for(size_t i=0;i<live.skill_count;i++)if(live.skills[i].id==id)skill=&live.skills[i];
 for(size_t i=0;i<GG_SKILL_COUNT;i++)if(gg_skill_texts[i].id==id)name=tr(gg_skill_texts[i].name);
 if(!skill)return;snprintf(out,capacity,tr("dmGrowthSelectedSkill"),name,v.learned[id],v.targets[id],v.bonuses[id]);
 line(out,capacity,"\n");line(out,capacity,tr("dmGrowthSkillRequiredLevel"),skill->level);
 int reason=gg_skill_allowed(skill,&live.character);
 const char *key=reason==GG_NO_POINTS?"dmGrowthNoPoints":reason==GG_LEVEL?"dmGrowthLevelLocked":reason==GG_PREREQUISITE?"dmGrowthPrerequisiteLocked":reason!=GG_OK?"dmGrowthAllocationLocked":v.learned[id]>v.targets[id]?"dmGrowthExtraInvested":v.targets[id]==0?"dmGrowthNotInStage":v.learned[id]>=v.targets[id]?"dmGrowthStageComplete":"dmGrowthCanAllocate";
 line(out,capacity,"\n%s",tr(key));
 if(reason==GG_PREREQUISITE)for(int k=0;k<3;k++){int p=skill->prerequisites[k];if(p<0||p>=GG_MAX_SKILLS||live.character.skills[p]>0)continue;for(size_t i=0;i<GG_SKILL_COUNT;i++)if(gg_skill_texts[i].id==p)line(out,capacity,"\n%s",tr(gg_skill_texts[i].name));}
}
void dm_growth_attribute_detail(int attribute,char *out,size_t capacity){
 if(!out||!capacity)return;*out=0;if(attribute<0||attribute>3||!live.character.valid)return;
 const char *keys[]={"dmGrowthStrengthReason","dmGrowthDexterityReason","dmGrowthVitalityReason","dmGrowthEnergyReason"};snprintf(out,capacity,"%s",tr(keys[attribute]));
}

int dm_growth_ui_close_pointer(int phase,int hit){
 static unsigned pressed_generation;static int pressed;
 if(!dm_growth_ui_active()){pressed=0;return 0;}
 if(phase==1){pressed=hit;pressed_generation=view.generation;return hit;}
 if(phase==2){int captured=pressed;pressed=0;if(captured&&hit&&pressed_generation==view.generation)dm_growth_ui_action("back");return captured;}
 return 0;
}
