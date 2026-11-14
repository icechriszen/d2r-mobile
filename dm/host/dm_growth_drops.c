/* Uses the original landing hook. Notifications never pick up or identify items. */
#include "dm.h"
#include "dm_i18n.h"
#include "../growth/generated/catalog.h"
#include "../growth/dm_growth_store.h"
#include "../growth/dm_growth_ui.h"
#include <stdatomic.h>
static pthread_mutex_t mu=PTHREAD_MUTEX_INITIALIZER;
static uint64_t wanted_runes;static unsigned wanted_items;
static uint32_t seen[128];static unsigned cursor;static int seen_count;
static int notices[16];static unsigned notice_read,notice_write;static uint64_t notice_frame,last_frame;
void dm_growth_drops_set(const cJSON *doc,const gg_inventory *inventory){
 gg_goal goals[GG_MAX_GOALS]={0};size_t n=0;unsigned items=0;gg_allocation a;uint64_t runes=0;
 const cJSON *reminders=cJSON_GetObjectItemCaseSensitive(doc,"reminders"),*list=cJSON_GetObjectItemCaseSensitive(doc,"goals");
 if(cJSON_IsTrue(reminders))for(const cJSON *g=list?list->child:NULL;g&&n<GG_MAX_GOALS;g=g->next){const cJSON *id=cJSON_GetObjectItemCaseSensitive(g,"id");if(!cJSON_IsString(id)||cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(g,"done")))continue;
  for(size_t i=0;i<GG_ITEM_COUNT;i++)if(!strcmp(id->valuestring,gg_items[i].id)){items|=1u<<i;goals[n]=(gg_goal){.key=(int)i,.rune_count=gg_items[i].nr};memcpy(goals[n++].rune,gg_items[i].runes,sizeof gg_items[i].runes);break;}}
 if(inventory&&gg_allocate_runes(goals,n,inventory,&a)==GG_OK)for(size_t i=0;i<n;i++)for(int r=0;r<GG_RUNES;r++)if(a.missing[i][r])runes|=1ull<<r;
 pthread_mutex_lock(&mu);wanted_items=items;wanted_runes=runes;if(!doc){seen_count=cursor=0;notice_frame=last_frame=0;}if(!cJSON_IsTrue(reminders)){notice_read=notice_write=0;}pthread_mutex_unlock(&mu);
}
static int drop_candidate(uint8_t *b,uint64_t item,uint32_t code,uint32_t quality,uint64_t runes,unsigned items){
 unsigned a=(code>>8)&255,z=(code>>16)&255;int found=0;
 if((code&255)=='r'&&a>='0'&&a<='3'&&z>='0'&&z<='9'){int r=(int)(a-'0')*10+(int)(z-'0')-1;if(r>=0&&r<33&&(runes&(1ull<<r)))found=r+1;}
 int dm_growth_matches_base(uint8_t*,uint64_t,const char*);
 for(size_t i=0;!found&&i<GG_ITEM_COUNT;i++)if(items&(1u<<i)){const gg_item_data *g=&gg_items[i];if(g->nr?dm_growth_matches_base(b,item,g->name):(quality==7&&!memcmp(&code,g->base,3)))found=100+(int)i;}
 return found;
}
static void drop_record(uint32_t id,int found){
 if(!found)return;pthread_mutex_lock(&mu);for(int i=0;i<seen_count;i++)if(seen[i]==id){pthread_mutex_unlock(&mu);return;}seen[cursor++%128]=id;if(seen_count<128)seen_count++;if(notice_write-notice_read<16)notices[notice_write++%16]=found;pthread_mutex_unlock(&mu);
}
void dm_growth_drop_land(uint8_t *b,uint64_t item){
 if(!b||!item||*(uint32_t*)item!=4)return;uint64_t data=*(uint64_t*)(item+0x10);if(!data)return;
 pthread_mutex_lock(&mu);uint64_t runes=wanted_runes;unsigned items=wanted_items;pthread_mutex_unlock(&mu);if(!items&&!runes)return;
 uint32_t code=((uint32_t(*)(uint64_t))(b+0x570260))(item);
 drop_record(*(uint32_t*)(item+8),drop_candidate(b,item,code,*(uint32_t*)data,runes,items));
}
void dm_growth_drops_pump(uint8_t *b){
 uint64_t dm_guest_frame(void);uint64_t frame=dm_guest_frame();if(!b)return;
 pthread_mutex_lock(&mu);if(frame<last_frame)notice_frame=0;last_frame=frame;
 if(frame<notice_frame){pthread_mutex_unlock(&mu);return;}
 int n=0;while(notice_read<notice_write){int candidate=notices[notice_read++%16];
  // A goal may have been removed/completed, or a rune acquired, while the
  // previous five-second notice was visible. Never publish that stale alert.
  if(candidate>0&&candidate<=GG_RUNES&&(wanted_runes&(1ull<<(candidate-1)))){n=candidate;break;}
  if(candidate>=100&&candidate-100<(int)GG_ITEM_COUNT&&(wanted_items&(1u<<(candidate-100)))){n=candidate;break;}}
 if(n)notice_frame=frame+300;pthread_mutex_unlock(&mu);if(!n)return;char message[512],key[10];const char *name;
 if(n<100){snprintf(key,sizeof key,"r%02d",n);name=dm_growth_text(key);}else if(n-100<(int)GG_ITEM_COUNT)name=dm_growth_text(gg_items[n-100].name);else return;
 snprintf(message,sizeof message,dm_str(b,n<100?"dmGrowthDropRune":"dmGrowthDropCandidate"),name);void dm_game_notice(uint8_t*,const char*);dm_game_notice(b,message);
}
