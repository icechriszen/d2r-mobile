#include "../../host/dm_growth_drops.c"
#include <assert.h>

static uint64_t frame;
static int emitted,base_match;
static char last_notice[512];
uint64_t dm_guest_frame(void){return frame;}
const char *dm_growth_text(const char *key){return key;}
const char *dm_str(uint8_t *b,const char *key){(void)b;(void)key;return "Candidate: %s";}
void dm_game_notice(uint8_t *b,const char *text){(void)b;emitted++;snprintf(last_notice,sizeof last_notice,"%s",text);}
int dm_growth_matches_base(uint8_t *b,uint64_t item,const char *key){(void)b;(void)item;(void)key;return base_match;}
static uint32_t code(const char *s){uint32_t c=0;memcpy(&c,s,3);return c;}

int main(void){
 uint8_t b=0;gg_inventory inventory={.covered=1u<<GG_BAG,.observed=1u<<GG_BAG};
 cJSON *doc=cJSON_Parse("{\"reminders\":true,\"goals\":[{\"id\":\"stealth\",\"done\":false}]}");assert(doc);
 dm_growth_drops_set(doc,&inventory);
 assert(wanted_items==1u&&wanted_runes==((1ull<<6)|(1ull<<4)));
 assert(drop_candidate(&b,1,code("r07"),2,wanted_runes,wanted_items)==7);
 assert(!drop_candidate(&b,1,code("r34"),2,wanted_runes,wanted_items));
 assert(!drop_candidate(&b,1,code("r00"),2,wanted_runes,wanted_items));
 base_match=1;assert(drop_candidate(&b,1,code("qui"),2,0,1)==100);base_match=0;
 int unique=-1;for(size_t i=0;i<GG_ITEM_COUNT;i++)if(gg_items[i].kind){unique=(int)i;break;}assert(unique>=0);
 assert(drop_candidate(&b,1,code(gg_items[unique].base),7,0,1u<<unique)==100+unique);
 assert(!drop_candidate(&b,1,code(gg_items[unique].base),6,0,1u<<unique));

 drop_record(7,7);drop_record(7,7);assert(notice_write-notice_read==1);
 frame=1000;dm_growth_drops_pump(&b);assert(emitted==1&&strstr(last_notice,"r07"));
 drop_record(8,5);frame=1001;dm_growth_drops_pump(&b);assert(emitted==1);
 // Newly acquired runes invalidate queued reminders, even before the next
 // frame's landing hook has an opportunity to publish another candidate.
 inventory.rune[GG_BAG][4]=inventory.rune[GG_BAG][6]=1;
 dm_growth_drops_set(doc,&inventory);assert(!wanted_runes);
 frame=1400;dm_growth_drops_pump(&b);assert(emitted==1&&notice_read==notice_write);
 drop_record(9,100);
 cJSON *goal=cJSON_GetArrayItem(cJSON_GetObjectItem(doc,"goals"),0);
 cJSON_ReplaceItemInObject(goal,"done",cJSON_CreateTrue());dm_growth_drops_set(doc,&inventory);
 frame=1700;dm_growth_drops_pump(&b);assert(emitted==1); // completed goal never alerts

 cJSON_ReplaceItemInObject(goal,"done",cJSON_CreateFalse());memset(&inventory,0,sizeof inventory);
 dm_growth_drops_set(doc,&inventory);drop_record(10,7);frame=10000;dm_growth_drops_pump(&b);assert(emitted==2);
 drop_record(11,5);frame=1;dm_growth_drops_pump(&b);assert(emitted==3); // guest frame reset does not silence the new session
 drop_record(12,7);cJSON_ReplaceItemInObject(doc,"reminders",cJSON_CreateFalse());dm_growth_drops_set(doc,&inventory);
 frame=1000;dm_growth_drops_pump(&b);assert(emitted==3&&notice_read==notice_write);
 dm_growth_drops_set(NULL,NULL);assert(!wanted_items&&!wanted_runes&&!seen_count&&!notice_frame);
 cJSON_Delete(doc);
 puts("PASS: drop candidates, duplicate suppression, stale goals/runes, disabled reminders and frame/session reset; notifications only");
 return 0;
}
