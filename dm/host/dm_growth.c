/* Native main-thread lifetime for the portable guide and its background metadata queue. */
#include "dm.h"
#include "dm_cursor.h"
#include "dm_input.h"
#include "dm_i18n.h"
#include "dm_textbox_core.h"
#include "../growth/dm_growth_ui.h"
#include "../growth/generated/catalog.h"
#include "../sync/dm_sync.h"
#include <stdatomic.h>
#include <time.h>
void dm_growth_drops_set(const cJSON*,const gg_inventory*);void dm_growth_drops_pump(uint8_t*);
static gg_store *current_store;
static gg_live current_live;
static char current_profile[65],current_account[65];
static _Atomic int network_busy;
static time_t next_sync;
static int points_requested,points_tries;static uint64_t points_frame;
static void growth_state(const char *state){
    static const char *last; if(last&&!strcmp(last,state))return;last=state;
    LOG("Growth guide: %s",state);
}
static void growth_unavailable(const char *state){
    growth_state(state);current_live.character.valid=0;
    dm_growth_drops_set(NULL,NULL);dm_growth_ui_attach(NULL,NULL);
}
int dm_r2_account_key(char out[65]);
static const char *jstr(const cJSON *o,const char *key){const cJSON *v=cJSON_GetObjectItemCaseSensitive(o,key);return cJSON_IsString(v)?v->valuestring:"";}
const char *dm_growth_text(const char *key){
    // Main-thread ring: several translated entity names may be arguments of one formatter.
    static char values[32][4096];static unsigned slot;char *dst=values[slot++%32];const char *s=dm_ui(key);
    for(int i=0;i<g_nmod;i++)if(!strcmp(g_mod[i].name,"main")){s=dm_str(g_mod[i].base,key);break;}
    dm_textbox_ensure_loaded();char *rewritten=NULL;size_t n=0;
    if(dm_textbox_rewrite(s,strlen(s),&rewritten,&n)&&rewritten){snprintf(dst,4096,"%s",rewritten);free(rewritten);}else snprintf(dst,4096,"%s",s);
    const char *untag=dm_untag(dst);if(untag!=dst)memmove(dst,untag,strlen(untag)+1);return dst;
}
static int growth_request(void *context,const char *method,const char *route,const cJSON *body,cJSON **out){dm_r2_aux_request request=*(dm_r2_aux_request*)context;int code;*out=request(method,route,body,&code);return code;}
static void sync_job(dm_r2_aux_request request,void *context,const char *account){
    (void)account;gg_store_sync(context,growth_request,&request);atomic_store(&network_busy,0);
}
enum gg_sync_availability dm_growth_sync_availability(void){
    if(!dm_r2_enabled())return GG_SYNC_DISCONNECTED;
    return atomic_load(&network_busy)?GG_SYNC_BUSY:GG_SYNC_READY;
}
void dm_growth_ui_sync(void){
    if(!current_store||!dm_r2_enabled()||atomic_exchange(&network_busy,1))return;
    if(!dm_r2_aux_submit(sync_job,current_store))atomic_store(&network_busy,0);next_sync=time(NULL)+30;
}
static void navigate(int destination){
    points_requested=destination;points_tries=0;points_frame=0;
    // Use the original Back action. Its Apply/Discard modal remains under player control.
    // The navigation pump will wait until both Settings and that modal have closed.
    dm_ui_key_pulse(DM_BTN_B,4);
}
void dm_growth_open_points(int attributes){navigate(attributes?2:1);}
void dm_growth_open_inventory(int cube){(void)cube;navigate(3);}
void dm_growth_update(uint64_t root){
    (void)root;uint64_t dm_guest_frame(void);uint64_t frame=dm_guest_frame();
    if(points_requested&&!dm_ui_panel_shown("VideoOptionsPanel")&&!dm_ui_panel_shown("OptionsPanel")&&!dm_ui_panel_shown("ConfirmationModal")){
        const char *panel=points_requested==3?"PlayerInventoryExpansionLayout":points_requested==2?"CharacterStatsPanel":"SkillsTreePanel";
        if(dm_ui_panel_shown(panel)||points_tries>=9)points_requested=0;
        else if(frame>=points_frame+24&&current_live.character.valid){dm_ui_key_pulse(dm_ui_panel_shown("UISwitcher")?DM_BTN_R:DM_BTN_PLUS,4);points_frame=frame;points_tries++;}
    }
    for(int i=0;i<g_nmod;i++)if(!strcmp(g_mod[i].name,"main"))dm_growth_drops_pump(g_mod[i].base);
    static uint64_t sampled;static int sampled_once;
    if(sampled_once&&frame>=sampled&&frame-sampled<12)return;sampled=frame;sampled_once=1;
    gg_live sample;if(!dm_growth_sample(&sample)){growth_unavailable("waiting for character");return;}
    cJSON *initial=gg_document_new(sample.name,sample.character.class_id,sample.character.mode,sample.hardcore);if(!initial){growth_unavailable("character identity unavailable");return;}
    const char *profile=jstr(initial,"profile"),*save=getenv("DM_SAVE");char account[65]="local";dm_r2_account_key(account);
    if(strcmp(profile,current_profile)||strcmp(account,current_account)){
        if(atomic_load(&network_busy)){growth_unavailable("waiting for previous plan upload");cJSON_Delete(initial);return;}
        char rootpath[2048];if(gg_store_root(save,account,rootpath,sizeof rootpath)){growth_unavailable("save directory unavailable");cJSON_Delete(initial);return;}
        gg_store *next=gg_store_open(rootpath,initial);if(!next){growth_unavailable("route journal unavailable");cJSON_Delete(initial);return;}
        if(!strcmp(account,"local")&&current_store&&!strcmp(profile,current_profile)){
            cJSON *old=gg_store_view(current_store),*nv=gg_store_view(next);
            gg_store_edit(next,cJSON_GetObjectItemCaseSensitive(old,"document"),(uint64_t)cJSON_GetObjectItemCaseSensitive(nv,"generation")->valuedouble);
            cJSON_Delete(old);cJSON_Delete(nv);
        }
        // First connection carries the existing local plan as an explicit dirty edit.
        // The server will preserve both if a different plan already exists remotely.
        if(strcmp(account,"local")){
            cJSON *next_view=gg_store_view(next);if(cJSON_IsNull(cJSON_GetObjectItemCaseSensitive(next_view,"base"))&&!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(next_view,"dirty"))){
                char localpath[2048];gg_store *offline=gg_store_root(save,"local",localpath,sizeof localpath)?NULL:gg_store_open(localpath,initial);
                if(offline){cJSON *v=gg_store_view(offline);const cJSON *d=cJSON_GetObjectItemCaseSensitive(v,"document");
                    if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(v,"dirty")))gg_store_edit(next,d,(uint64_t)cJSON_GetObjectItemCaseSensitive(next_view,"generation")->valuedouble);
                    cJSON_Delete(v);gg_store_close(offline);
                }
            }cJSON_Delete(next_view);
        }
        dm_growth_ui_attach(NULL,NULL);gg_store_close(current_store);current_store=next;snprintf(current_profile,sizeof current_profile,"%s",profile);snprintf(current_account,sizeof current_account,"%s",account);next_sync=0;
    }
    growth_state("character and route journal ready");cJSON_Delete(initial);cJSON *v=gg_store_view(current_store);dm_growth_drops_set(cJSON_GetObjectItemCaseSensitive(v,"document"),&sample.inventory);cJSON_Delete(v);current_live=sample;dm_growth_ui_attach(current_store,&current_live);
    if(time(NULL)>=next_sync&&dm_growth_ui_view()->page!=GG_UI_CONFIRM)dm_growth_ui_sync();
}

void dm_growth_navigation_leave(void){points_requested=points_tries=0;points_frame=0;}

const char *dm_growth_item_description(int item){
 static int previous=-1,language=-1;static char result[8192];static uint64_t updated;uint64_t dm_guest_frame(void);uint64_t frame=dm_guest_frame();
 if(!current_live.character.valid||item<0||item>=(int)GG_ITEM_COUNT)return "";
 int lang=dm_lang_index();if(previous!=item||language!=lang||frame-updated>600){
  int dm_growth_runeword_description(const char*,char*,size_t),dm_growth_unique_description(const char*,char*,size_t);char raw[8192]={0};
  int ok=gg_items[item].kind?dm_growth_unique_description(gg_items[item].name,raw,sizeof raw):dm_growth_runeword_description(gg_items[item].name,raw,sizeof raw);
  gg_tooltip_plain(ok?raw:"",result,sizeof result);previous=item;language=lang;updated=frame;
 }return result;
}
