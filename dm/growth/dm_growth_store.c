#include "dm_growth_store.h"
#include "generated/catalog.h"
#include "../sync/dm_sync.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <math.h>
#include <time.h>
#include <limits.h>

struct gg_store {pthread_mutex_t mu,run;char file[2048],profile[65];cJSON *state;};
static const cJSON *get(const cJSON *o,const char *k){return cJSON_GetObjectItemCaseSensitive(o,k);}
static const char *str(const cJSON *o,const char *k){const cJSON *v=get(o,k);return cJSON_IsString(v)?v->valuestring:"";}
static void put(cJSON *o,const char *k,cJSON *v){cJSON_DeleteItemFromObjectCaseSensitive(o,k);cJSON_AddItemToObject(o,k,v);}
static int integer(const cJSON *v,int lo,int hi){return cJSON_IsNumber(v)&&isfinite(v->valuedouble)&&v->valuedouble==v->valueint&&v->valueint>=lo&&v->valueint<=hi;}
static int hex(const char *s,size_t n){if(!s||strlen(s)!=n)return 0;for(size_t i=0;i<n;i++)if(!strchr("0123456789abcdef",s[i]))return 0;return 1;}
int gg_store_root(const char *save,const char *account,char *out,size_t capacity){
 if(!save||!account||!out||!capacity||(!hex(account,64)&&strcmp(account,"local")))return -1;
 char canonical[PATH_MAX];struct stat st;
 // /var/mobile is a system alias on Apple. Resolve only the app-owned base;
 // gg_store_open still rejects symlinks in .growth, account and journal files.
 if(!realpath(save,canonical)||stat(canonical,&st)||!S_ISDIR(st.st_mode))return -1;
 int n=snprintf(out,capacity,"%s.growth/%s",canonical,account);
 return n<0||(size_t)n>=capacity?-1:0;
}
static int keys(const cJSON *o,const char *const *list,size_t n){if(!cJSON_IsObject(o)||cJSON_GetArraySize(o)!=(int)n)return 0;for(size_t i=0;i<n;i++){int count=0;for(const cJSON *p=o->child;p;p=p->next)if(p->string&&!strcmp(p->string,list[i]))count++;if(count!=1)return 0;}return 1;}
static int identity(const char *name,int cls,int mode,int hc,char out[65]){
 if(!name||!*name||strlen(name)>63||cls<0||cls>7||mode<1||mode>3||(cls==7&&mode!=3)||hc<0||hc>1)return 0;
 for(const unsigned char *p=(const unsigned char *)name;*p;p++)if(*p<32||*p==127||*p=='/'||*p=='\\')return 0;
 char *key=ds_path_key(name);if(!key)return 0;char text[300];int n=snprintf(text,sizeof text,"%d:%d:%d:%s",cls,mode,hc,key);free(key);if(n<0||n>=(int)sizeof text)return 0;ds_hash(text,(size_t)n,out);return 1;
}
cJSON *gg_document_new(const char *name,int cls,int mode,int hc){
 char profile[65];if(!identity(name,cls,mode,hc,profile))return NULL;
 cJSON *d=cJSON_CreateObject(),*c=cJSON_AddObjectToObject(d,"character");
 cJSON_AddNumberToObject(d,"schema",1);cJSON_AddStringToObject(d,"game",DS_GAME);cJSON_AddNumberToObject(d,"catalog",1);cJSON_AddStringToObject(d,"profile",profile);
 cJSON_AddStringToObject(c,"name",name);cJSON_AddNumberToObject(c,"classId",cls);cJSON_AddNumberToObject(c,"mode",mode);cJSON_AddBoolToObject(c,"hardcore",hc);
 cJSON_AddNullToObject(d,"route");cJSON_AddNumberToObject(d,"stage",0);cJSON_AddBoolToObject(d,"reminders",1);cJSON_AddArrayToObject(d,"goals");return d;
}
int gg_document_valid(const cJSON *d){
 static const char *const dk[]={"schema","game","catalog","profile","character","route","stage","reminders","goals"},*const ck[]={"name","classId","mode","hardcore"},*const gk[]={"id","done"};
 if(!keys(d,dk,9)||!integer(get(d,"schema"),1,1)||strcmp(str(d,"game"),DS_GAME)||!integer(get(d,"catalog"),1,1)||!integer(get(d,"stage"),0,3)||!cJSON_IsBool(get(d,"reminders")))return 0;
 const cJSON *c=get(d,"character"),*goals=get(d,"goals"),*route=get(d,"route");
 if(!keys(c,ck,4)||!integer(get(c,"classId"),0,7)||!integer(get(c,"mode"),1,3)||!cJSON_IsBool(get(c,"hardcore")))return 0;
 char profile[65];int cls=get(c,"classId")->valueint;if(!identity(str(c,"name"),cls,get(c,"mode")->valueint,cJSON_IsTrue(get(c,"hardcore")),profile)||strcmp(profile,str(d,"profile")))return 0;
 if(!cJSON_IsNull(route)){int found=0;for(size_t i=0;i<GG_ROUTE_COUNT;i++)if(!strcmp(str(d,"route"),gg_routes[i].id)&&gg_routes[i].rule.class_id==cls&&get(c,"mode")->valueint>=gg_routes[i].rule.required_mode)found=1;if(!found)return 0;}
 if(!cJSON_IsArray(goals)||cJSON_GetArraySize(goals)>GG_MAX_GOALS)return 0;
 unsigned seen=0;for(const cJSON *g=goals->child;g;g=g->next){if(!keys(g,gk,2)||!cJSON_IsBool(get(g,"done")))return 0;int found=-1;for(size_t i=0;i<GG_ITEM_COUNT;i++)if(!strcmp(str(g,"id"),gg_items[i].id))found=(int)i;if(found<0||(seen&(1u<<found)))return 0;seen|=1u<<found;}return 1;
}
static int revision(const cJSON *r,const char *profile){return cJSON_IsObject(r)&&hex(str(r,"id"),32)&&gg_document_valid(get(r,"document"))&&!strcmp(str(get(r,"document"),"profile"),profile);}
static uint64_t generation(const cJSON *s){const cJSON *v=get(s,"generation");return cJSON_IsNumber(v)?(uint64_t)v->valuedouble:0;}
static int save(gg_store *s,cJSON *next){
 /* A poll carrying the same head and conflicts must leave open confirmations valid. */
 if (s->state && cJSON_Compare(s->state, next, 1)) {
     cJSON_Delete(next);
     return 0;
 }
 put(next,"generation",cJSON_CreateNumber((double)(generation(s->state)+1)));char *text=cJSON_PrintUnformatted(next);
 int rc=text?ds_write(s->file,text,strlen(text)):-1;free(text);if(rc){cJSON_Delete(next);return -1;}cJSON_Delete(s->state);s->state=next;return 0;
}
static void status(cJSON *s,const char *code){put(s,"status",cJSON_CreateString(code));}
static int clean_state(const cJSON *s,const char *profile){
 if(!cJSON_IsObject(s)||!integer(get(s,"schema"),1,1)||!gg_document_valid(get(s,"document"))||strcmp(str(get(s,"document"),"profile"),profile)||!cJSON_IsBool(get(s,"dirty"))||!cJSON_IsBool(get(s,"paused")))return 0;
 const cJSON *g=get(s,"generation");if(!cJSON_IsNumber(g)||!isfinite(g->valuedouble)||g->valuedouble<1||g->valuedouble>9007199254740000.0||floor(g->valuedouble)!=g->valuedouble)return 0;
 if(!cJSON_IsNull(get(s,"base"))&&!hex(str(s,"base"),32))return 0;
 if(get(s,"localConflict")&&!hex(str(s,"localConflict"),32))return 0;
 for(int i=0;i<2;i++){const cJSON *p=get(s,i?"showAttributes":"showSkills");if(p&&!cJSON_IsBool(p))return 0;}
 const cJSON *p=get(s,"pending");if(!cJSON_IsNull(p)){
  const cJSON *b=get(p,"body");if(!cJSON_IsObject(p)||(!strcmp(str(p,"action"),"commit")?0:strcmp(str(p,"action"),"resolve"))||!hex(str(b,"operation"),32)||(!cJSON_IsNull(get(b,"base"))&&!hex(str(b,"base"),32))||!gg_document_valid(get(b,"document"))||strcmp(str(get(b,"document"),"profile"),profile))return 0;
 }
 if(!strcmp(str(p,"action"),"resolve")&&(!gg_document_valid(get(p,"before"))||strcmp(str(get(p,"before"),"profile"),profile)))return 0;
 const cJSON *history=get(s,"history");if(!cJSON_IsArray(history)||cJSON_GetArraySize(history)>50)return 0;for(const cJSON *h=history->child;h;h=h->next)if(!gg_document_valid(h)||strcmp(str(h,"profile"),profile))return 0;
 const cJSON *r=get(s,"remote"),*cs=get(s,"conflicts");if(!cJSON_IsNull(r)&&!revision(r,profile))return 0;if(!cJSON_IsArray(cs)||cJSON_GetArraySize(cs)>100)return 0;for(const cJSON *c=cs->child;c;c=c->next)if(!revision(c,profile))return 0;return 1;
}
/* Older journals saved the conflicting revisions but not the submitting device's
   operation ID. Recover it only if one revision matches this local plan. */
static const char *local_conflict_id(const cJSON *state) {
    const char *recorded = str(state, "localConflict");
    const cJSON *conflicts = get(state, "conflicts");
    const char *match = NULL;
    for (const cJSON *r = conflicts ? conflicts->child : NULL; r; r = r->next) {
        const char *id = str(r, "id");
        if (*recorded) {
            if (!strcmp(id, recorded)) return id;
        } else if (cJSON_Compare(get(r, "document"), get(state, "document"), 1)) {
            if (match) return NULL;
            match = id;
        }
    }
    return match;
}
gg_store *gg_store_open(const char *root,const cJSON *initial){
 if(!root||!gg_document_valid(initial)||ds_mkdirs(root))return NULL;gg_store *s=calloc(1,sizeof *s);if(!s)return NULL;
 snprintf(s->profile,sizeof s->profile,"%s",str(initial,"profile"));if(snprintf(s->file,sizeof s->file,"%s/%s.json",root,s->profile)>=(int)sizeof s->file){free(s);return NULL;}
 size_t n;unsigned char *data=ds_read(s->file,&n);struct stat st;int exists=!lstat(s->file,&st);if(data){s->state=n<=1024*1024?cJSON_ParseWithLength((char *)data,n):NULL;free(data);if(!clean_state(s->state,s->profile)){cJSON_Delete(s->state);free(s);return NULL;}}
 else if(exists||errno!=ENOENT){free(s);return NULL;}
 pthread_mutex_init(&s->mu,NULL);pthread_mutex_init(&s->run,NULL);
 if(!s->state){s->state=cJSON_CreateObject();cJSON *s0=cJSON_CreateObject();cJSON_AddNumberToObject(s0,"schema",1);put(s0,"document",cJSON_Duplicate(initial,1));cJSON_AddNullToObject(s0,"base");cJSON_AddBoolToObject(s0,"dirty",0);cJSON_AddBoolToObject(s0,"paused",0);cJSON_AddNullToObject(s0,"pending");cJSON_AddNullToObject(s0,"remote");cJSON_AddArrayToObject(s0,"conflicts");cJSON_AddArrayToObject(s0,"history");status(s0,"local");if(save(s,s0)){gg_store_close(s);return NULL;}}
 /* Recover legacy ownership while the originally submitted document is still
    available, before the player can make another local edit. */
 if (cJSON_IsTrue(get(s->state, "paused")) && !get(s->state, "localConflict")) {
     const char *id = local_conflict_id(s->state);
     if (id) {
         cJSON *migrated = cJSON_Duplicate(s->state, 1);
         put(migrated, "localConflict", cJSON_CreateString(id));
         if (save(s, migrated)) { gg_store_close(s); return NULL; }
     }
 }
 return s;
}
void gg_store_close(gg_store *s){if(!s)return;pthread_mutex_lock(&s->run);pthread_mutex_lock(&s->mu);cJSON_Delete(s->state);pthread_mutex_unlock(&s->mu);pthread_mutex_unlock(&s->run);pthread_mutex_destroy(&s->mu);pthread_mutex_destroy(&s->run);free(s);}
uint64_t gg_store_generation(gg_store *s){if(!s)return 0;pthread_mutex_lock(&s->mu);uint64_t g=generation(s->state);pthread_mutex_unlock(&s->mu);return g;}
cJSON *gg_store_view(gg_store *s){if(!s)return NULL;pthread_mutex_lock(&s->mu);cJSON *v=cJSON_Duplicate(s->state,1);pthread_mutex_unlock(&s->mu);return v;}
int gg_store_points_enabled(gg_store *s,int attributes){
 if(!s||attributes<0||attributes>1)return 0;pthread_mutex_lock(&s->mu);
 int on=!cJSON_IsFalse(get(s->state,attributes?"showAttributes":"showSkills"));pthread_mutex_unlock(&s->mu);return on;
}
int gg_store_points_toggle(gg_store *s,int attributes){
 if(!s||attributes<0||attributes>1)return -1;const char *key=attributes?"showAttributes":"showSkills";
 pthread_mutex_lock(&s->mu);cJSON *v=cJSON_Duplicate(s->state,1);put(v,key,cJSON_CreateBool(cJSON_IsFalse(get(v,key))));
 int rc=save(s,v);pthread_mutex_unlock(&s->mu);return rc;
}
int gg_store_edit(gg_store *s,const cJSON *d,uint64_t gen){
 if(!s||!gg_document_valid(d)||strcmp(str(d,"profile"),s->profile))return -1;
 pthread_mutex_lock(&s->mu);int rc=-2;if(gen==generation(s->state)){
  cJSON *v=cJSON_Duplicate(s->state,1);put(v,"document",cJSON_Duplicate(d,1));put(v,"editedAt",cJSON_CreateNumber((double)time(NULL)*1000));put(v,"dirty",cJSON_CreateTrue());status(v,cJSON_IsTrue(get(v,"paused"))?"conflict":"pending");rc=save(s,v);
 }pthread_mutex_unlock(&s->mu);return rc;
}
static cJSON *pending(const cJSON *state,const cJSON *d,const char *action,const char *base){
 cJSON *p=cJSON_CreateObject(),*b=cJSON_AddObjectToObject(p,"body");cJSON_AddStringToObject(p,"action",action);char id[33];ds_uuid(id);cJSON_AddStringToObject(b,"operation",id);put(b,"base",*base?cJSON_CreateString(base):cJSON_CreateNull());put(b,"document",cJSON_Duplicate(d,1));
 if (!strcmp(action, "resolve")) {
     cJSON *ids = cJSON_AddArrayToObject(b, "resolves");
     const char *id = local_conflict_id(state);
     if (id) cJSON_AddItemToArray(ids, cJSON_CreateString(id));
 }
 return p;
}
int gg_store_resolve(gg_store *s,const cJSON *d,uint64_t gen,const char *head){
 if(!s||!head||!gg_document_valid(d)||strcmp(str(d,"profile"),s->profile))return -1;pthread_mutex_lock(&s->mu);int rc=-2;
 if(gen==generation(s->state)&&cJSON_IsTrue(get(s->state,"paused"))&&cJSON_IsNull(get(s->state,"pending"))&&!strcmp(head,str(get(s->state,"remote"),"id"))){
  cJSON *v=cJSON_Duplicate(s->state,1);cJSON *p=pending(v,d,"resolve",head);put(p,"before",cJSON_Duplicate(get(v,"document"),1));put(v,"pending",p);status(v,"pending");rc=save(s,v);
 }pthread_mutex_unlock(&s->mu);return rc;
}
static int error(gg_store *s,int code){pthread_mutex_lock(&s->mu);cJSON *v=cJSON_Duplicate(s->state,1);status(v,code==401?"unauthorized":code==404?"unsupported":code==422?"incompatible":"offline");int rc=save(s,v);pthread_mutex_unlock(&s->mu);return rc?rc:-3;}
static int send_pending(gg_store *s,gg_request request,void *ctx){
 cJSON *v=gg_store_view(s),*p=cJSON_Duplicate(get(v,"pending"),1);cJSON_Delete(v);if(cJSON_IsNull(p)){cJSON_Delete(p);return 0;}
 char route[180];snprintf(route,sizeof route,"/v1/goals/%s/%s",s->profile,str(p,"action"));cJSON *reply=NULL;int code=request(ctx,"POST",route,get(p,"body"),&reply),rc=-3;
 const cJSON *rev=get(reply,"revision"),*remote=get(reply,"head"),*conflict=get(reply,"conflict");
 if((code==200||code==201)&&(!revision(rev,s->profile)||strcmp(str(rev,"id"),str(get(p,"body"),"operation"))||!cJSON_Compare(get(rev,"document"),get(get(p,"body"),"document"),1)))code=422;
 if(code==409&&((!cJSON_IsNull(remote)&&!revision(remote,s->profile))||(!strcmp(str(reply,"error"),"conflict")&&!revision(conflict,s->profile))))code=422;
 if (code == 409 && revision(conflict, s->profile) &&
     (strcmp(str(conflict, "id"), str(get(p, "body"), "operation")) ||
      !cJSON_Compare(get(conflict, "document"), get(get(p, "body"), "document"), 1))) code = 422;
 if(code==200||code==201||code==409){pthread_mutex_lock(&s->mu);v=cJSON_Duplicate(s->state,1);
  if(code==200||code==201){
   /* A newer edit survives an in-flight response. Choosing remote only replaces the confirmed document. */
   if(!strcmp(str(p,"action"),"resolve")&&cJSON_Compare(get(v,"document"),get(get(v,"pending"),"before"),1)){
    cJSON *history=cJSON_GetObjectItemCaseSensitive(v,"history");if(!cJSON_IsArray(history)){history=cJSON_CreateArray();put(v,"history",history);}cJSON_InsertItemInArray(history,0,cJSON_Duplicate(get(v,"document"),1));while(cJSON_GetArraySize(history)>50)cJSON_DeleteItemFromArray(history,50);
    put(v,"document",cJSON_Duplicate(get(rev,"document"),1));
   }
   put(v,"base",cJSON_CreateString(str(rev,"id")));put(v,"remote",cJSON_Duplicate(rev,1));put(v,"paused",cJSON_CreateFalse());put(v,"conflicts",cJSON_CreateArray());
   cJSON_DeleteItemFromObjectCaseSensitive(v, "localConflict");
   int dirty=!cJSON_Compare(get(v,"document"),get(rev,"document"),1);put(v,"dirty",cJSON_CreateBool(dirty));status(v,dirty?"pending":"synced");
  }else{
   put(v,"paused",cJSON_CreateTrue());if(remote)put(v,"remote",cJSON_Duplicate(remote,1));
   if (revision(conflict, s->profile)) {
       put(v, "localConflict", cJSON_CreateString(str(conflict, "id")));
       cJSON *cs = cJSON_CreateArray();
       cJSON_AddItemToArray(cs, cJSON_Duplicate(conflict, 1));
       put(v, "conflicts", cs);
   }
   status(v,"conflict");
  }
  put(v,"pending",cJSON_CreateNull());rc=save(s,v);pthread_mutex_unlock(&s->mu);
 }else rc=error(s,code);
 cJSON_Delete(reply);cJSON_Delete(p);return rc;
}
int gg_store_sync(gg_store *s,gg_request request,void *ctx){
 if(!s||!request)return -1;if(pthread_mutex_trylock(&s->run))return -2;
 cJSON *v=gg_store_view(s);int had_pending=!cJSON_IsNull(get(v,"pending"));cJSON_Delete(v);int rc=0;
 if(had_pending&&(rc=send_pending(s,request,ctx)))goto done;
 char route[160];snprintf(route,sizeof route,"/v1/goals/%s",s->profile);cJSON *reply=NULL;int code=request(ctx,"GET",route,NULL,&reply);
 const cJSON *head=get(reply,"head"),*conflicts=get(reply,"conflicts");
 int valid=code==200&&integer(get(reply,"schema"),1,1)&&!strcmp(str(reply,"game"),DS_GAME)&&integer(get(reply,"catalog"),1,1)&&(cJSON_IsNull(head)||revision(head,s->profile))&&cJSON_IsArray(conflicts)&&cJSON_GetArraySize(conflicts)<=100;
 for(const cJSON *c=valid?conflicts->child:NULL;c;c=c->next)if(!revision(c,s->profile))valid=0;
 if(!valid){rc=error(s,code==200?422:code);cJSON_Delete(reply);goto done;}
 pthread_mutex_lock(&s->mu);v=cJSON_Duplicate(s->state,1);put(v,"remote",cJSON_Duplicate(head,1));put(v,"conflicts",cJSON_Duplicate(conflicts,1));
 if(cJSON_IsTrue(get(v,"paused"))){status(v,"conflict");}
 else if(cJSON_IsTrue(get(v,"dirty"))){
  if(revision(head,s->profile)&&cJSON_Compare(get(v,"document"),get(head,"document"),1)){put(v,"base",cJSON_CreateString(str(head,"id")));put(v,"dirty",cJSON_CreateFalse());status(v,"synced");}
  else {put(v,"pending",pending(v,get(v,"document"),"commit",str(v,"base")));status(v,"pending");}
 }else{
  if(revision(head,s->profile)){put(v,"document",cJSON_Duplicate(get(head,"document"),1));put(v,"base",cJSON_CreateString(str(head,"id")));status(v,"synced");}else status(v,"local");
 }
 rc=save(s,v);pthread_mutex_unlock(&s->mu);cJSON_Delete(reply);if(!rc)rc=send_pending(s,request,ctx);
 done:pthread_mutex_unlock(&s->run);return rc;
}
