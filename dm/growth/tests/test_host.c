/* Exercise the real host lifetime with stepped/skipped presentation frames. */
#include "../../host/dm_growth.c"
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
module_t g_mod[MAX_MOD];int g_nmod;
static uint64_t frame=1;static gg_live fixture;static int calls,attached;
uint64_t dm_guest_frame(void){return frame;}
int dm_growth_sample(gg_live *out){calls++;*out=fixture;return out->character.valid;}
void dm_growth_ui_attach(gg_store *s,const gg_live *v){attached=s&&v&&v->character.valid;}
const gg_ui_view *dm_growth_ui_view(void){static gg_ui_view v;return &v;}
void dm_growth_drops_set(const cJSON *d,const gg_inventory *i){(void)d;(void)i;}
void dm_growth_drops_pump(uint8_t *b){(void)b;}
int dm_r2_enabled(void){return 0;}
int dm_r2_account_key(char out[65]){(void)out;return 0;}
int dm_r2_aux_submit(void (*job)(dm_r2_aux_request,void*,const char*),void *context){(void)job;(void)context;return 0;}
int dm_ui_panel_shown(const char *panel){(void)panel;return 0;}
void dm_ui_key_pulse(uint64_t keys,int frames){(void)keys;(void)frames;}
void dm_log(const char *fmt,...){(void)fmt;}
int main(void){
 char tmp[]="/private/tmp/d2r-guide-host-XXXXXX";assert(mkdtemp(tmp));char save[2048],alias[2048];
 snprintf(save,sizeof save,"%s/save",tmp);assert(!mkdir(save,0700));snprintf(alias,sizeof alias,"%s/alias",tmp);assert(!symlink(save,alias));setenv("DM_SAVE",alias,1);
 fixture.character=(gg_character){.valid=1,.class_id=1,.mode=3,.level=2};strcpy(fixture.name,"Hero");
 dm_growth_update(1);assert(attached&&calls==1&&current_store);
 frame=13;dm_growth_update(1);assert(attached&&calls==2);
 frame=27;dm_growth_update(1);assert(attached&&calls==3);dm_growth_update(1);assert(calls==3);
 // A frame reset is allowed; sampling cannot require a multiple of twelve.
 frame=0;dm_growth_update(1);assert(calls==4);
 frame=12;fixture.character.valid=0;dm_growth_update(1);assert(!attached);
 frame=24;fixture.character.valid=1;dm_growth_update(1);assert(attached);
 // Never show the old character's plan while switching during an upload.
 atomic_store(&network_busy,1);strcpy(fixture.name,"Second");frame=36;dm_growth_update(1);assert(!attached);
 atomic_store(&network_busy,0);frame=48;dm_growth_update(1);assert(attached);
 // A failed next identity must also clear the previous character's template.
 strcpy(fixture.name,"bad/name");frame=60;dm_growth_update(1);assert(!attached);
 gg_store_close(current_store);assert(!ds_remove(tmp));
 puts("PASS: aliased app root, skipped frames, pause/resume, character switch and failed identity");return 0;
}
