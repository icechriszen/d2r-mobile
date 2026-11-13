/* Used only by generated public-shell stubs. Table contents live in derived.tsv.
   One shared loader is registered even though the header has several consumers. */
#pragma once
#include "../host/dm_derived_rt.h"
#include "../sync/dm_sync.h"
typedef struct { int id; const char *name; int page,row,col; } gg_skill_text;
typedef struct { const char *id,*name,*base,*image; int kind,level,strength,dexterity,sockets,nr,runes[6]; } gg_item_data;
typedef struct { gg_route rule; const char *id,*name; int goals[16],goal_count; } gg_route_data;
typedef struct {int input,count,output;const char *gem;int version;} gg_recipe;
typedef struct {int item,difficulty,act;const char *monster,*area;} gg_source;
__attribute__((weak)) gg_skill gg_skills[GG_SKILL_COUNT];
__attribute__((weak)) gg_skill_text gg_skill_texts[GG_SKILL_COUNT];
__attribute__((weak)) gg_item_data gg_items[GG_ITEM_COUNT];
__attribute__((weak)) gg_route_data gg_routes[GG_ROUTE_COUNT];
__attribute__((weak)) gg_skill_step gg_catalog_steps[GG_ROUTE_COUNT][GG_MAX_STEPS];
__attribute__((weak)) const char *gg_gem_codes[GG_GEM_COUNT];
__attribute__((weak)) gg_recipe gg_recipes[GG_RECIPE_COUNT];
__attribute__((weak)) uint64_t gg_countess_runes[3];
__attribute__((weak)) gg_source gg_sources[GG_SOURCE_COUNT];
__attribute__((weak)) struct {int level,act;} gg_level_acts[GG_LEVEL_COUNT];
__attribute__((weak)) int gg_catalog_registered,gg_catalog_loaded;
__attribute__((weak)) cJSON *gg_catalog_document;
static inline int gg_catalog_ready(void){return gg_catalog_loaded;}
static inline const cJSON *gg_cr_get(const cJSON *o,const char *k){return cJSON_GetObjectItemCaseSensitive(o,k);}
static inline int gg_cr_int(const cJSON *o,const char *k){return gg_cr_get(o,k)->valueint;}
static inline const char *gg_cr_str(const cJSON *o,const char *k){return gg_cr_get(o,k)->valuestring;}
typedef struct {char *bytes;size_t n;int index,bad;} gg_cr_buffer;
static void gg_cr_chunk(char **fields,int n,void *context){
 gg_cr_buffer *b=context;if(b->bad||n!=2||atoi(fields[0])!=b->index++){b->bad=1;return;}
 cJSON *v=cJSON_Parse(fields[1]);if(!cJSON_IsString(v)){cJSON_Delete(v);b->bad=1;return;}
 size_t size=strlen(v->valuestring);if(size>6000||b->n+size>1024*1024){cJSON_Delete(v);b->bad=1;return;}
 char *p=realloc(b->bytes,b->n+size+1);if(!p){cJSON_Delete(v);b->bad=1;return;}b->bytes=p;memcpy(p+b->n,v->valuestring,size+1);b->n+=size;cJSON_Delete(v);
}
__attribute__((weak)) int gg_catalog_load(void){
 if(gg_catalog_loaded)return 0;gg_cr_buffer b={0};int rows=dm_derived_each("GROWTH",gg_cr_chunk,&b);char digest[65]={0};
 if(!b.bad&&b.n)ds_hash(b.bytes,b.n,digest);
 if(rows<1||b.bad||strcmp(digest,GG_CATALOG_HASH)){free(b.bytes);return -1;}
 /* The digest binds the exact validated generator output, including array lengths,
    numeric bounds, string values and references. No unverified record is dereferenced. */
 cJSON *d=cJSON_ParseWithLength(b.bytes,b.n);free(b.bytes);if(!d)return -1;
 const cJSON *skills=gg_cr_get(d,"skills"),*items=gg_cr_get(d,"items"),*routes=gg_cr_get(d,"routes"),*recipes=gg_cr_get(d,"recipes"),*sources=gg_cr_get(d,"sources"),*gems=gg_cr_get(d,"gems"),*levels=gg_cr_get(d,"levelActs");
 if(cJSON_GetArraySize(skills)!=GG_SKILL_COUNT||cJSON_GetArraySize(items)!=GG_ITEM_COUNT||cJSON_GetArraySize(routes)!=GG_ROUTE_COUNT||cJSON_GetArraySize(recipes)!=GG_RECIPE_COUNT||cJSON_GetArraySize(sources)!=GG_SOURCE_COUNT||cJSON_GetArraySize(gems)!=GG_GEM_COUNT||cJSON_GetArraySize(levels)!=GG_LEVEL_COUNT){cJSON_Delete(d);return -1;}
 for(int i=0;i<GG_SKILL_COUNT;i++){const cJSON *x=cJSON_GetArrayItem(skills,i);gg_skills[i]=(gg_skill){.id=gg_cr_int(x,"id"),.class_id=gg_cr_int(x,"class"),.level=gg_cr_int(x,"level"),.cap=gg_cr_int(x,"cap")};for(int j=0;j<3;j++)gg_skills[i].prerequisites[j]=cJSON_GetArrayItem(gg_cr_get(x,"prerequisites"),j)->valueint;
  gg_skill_texts[i]=(gg_skill_text){gg_cr_int(x,"id"),gg_cr_str(x,"nameKey"),gg_cr_int(x,"page"),gg_cr_int(x,"row"),gg_cr_int(x,"col")};}
 for(int i=0;i<GG_ITEM_COUNT;i++){const cJSON *x=cJSON_GetArrayItem(items,i),*rs=gg_cr_get(x,"runes");int nr=cJSON_GetArraySize(rs);gg_items[i]=(gg_item_data){.id=gg_cr_str(x,"id"),.name=gg_cr_str(x,"key"),.base=gg_cr_str(x,"base"),.image=gg_cr_str(x,"image"),.kind=!strcmp(gg_cr_str(x,"kind"),"unique"),.level=gg_cr_int(x,"level"),.strength=gg_cr_int(x,"strength"),.dexterity=gg_cr_int(x,"dexterity"),.sockets=nr,.nr=nr};for(int j=0;j<nr;j++)gg_items[i].runes[j]=cJSON_GetArrayItem(rs,j)->valueint;}
 for(int i=0;i<GG_ROUTE_COUNT;i++){const cJSON *x=cJSON_GetArrayItem(routes,i),*steps=gg_cr_get(x,"steps"),*goals=gg_cr_get(x,"goals");int cls=gg_cr_int(x,"classId"),ns=cJSON_GetArraySize(steps);gg_routes[i]=(gg_route_data){.rule={.id=i,.class_id=cls,.required_mode=cls==7?3:2,.step_count=(size_t)ns,.steps=gg_catalog_steps[i]},.id=gg_cr_str(x,"id"),.name=gg_cr_str(x,"nameKey"),.goal_count=cJSON_GetArraySize(goals)};
  for(int j=0;j<4;j++)gg_routes[i].rule.base[j]=cJSON_GetArrayItem(gg_cr_get(x,"base"),j)->valueint;
  for(int j=0;j<ns;j++){const cJSON *step=cJSON_GetArrayItem(steps,j);gg_catalog_steps[i][j]=(gg_skill_step){gg_cr_int(step,"id"),gg_cr_int(step,"target"),gg_cr_int(step,"fromLevel"),0};}
  for(int j=0;j<gg_routes[i].goal_count;j++)for(int k=0;k<GG_ITEM_COUNT;k++)if(!strcmp(cJSON_GetArrayItem(goals,j)->valuestring,gg_items[k].id))gg_routes[i].goals[j]=k;
 }
 for(int i=0;i<GG_RECIPE_COUNT;i++){const cJSON *x=cJSON_GetArrayItem(recipes,i);gg_recipes[i]=(gg_recipe){gg_cr_int(x,"input"),gg_cr_int(x,"count"),gg_cr_int(x,"output"),gg_cr_str(x,"gem"),gg_cr_int(x,"version")};}
 for(int i=0;i<GG_GEM_COUNT;i++)gg_gem_codes[i]=cJSON_GetArrayItem(gems,i)->valuestring;
 for(int i=0;i<3;i++)gg_countess_runes[i]=(uint64_t)cJSON_GetArrayItem(gg_cr_get(d,"countessRuneMasks"),i)->valuedouble;
 for(int i=0;i<GG_SOURCE_COUNT;i++){const cJSON *x=cJSON_GetArrayItem(sources,i);gg_sources[i]=(gg_source){gg_cr_int(x,"item"),gg_cr_int(x,"difficulty"),gg_cr_int(x,"act"),gg_cr_str(x,"monster"),gg_cr_str(x,"area")};}
 for(int i=0;i<GG_LEVEL_COUNT;i++){const cJSON *x=cJSON_GetArrayItem(levels,i);gg_level_acts[i].level=gg_cr_int(x,"level");gg_level_acts[i].act=gg_cr_int(x,"act");}
 gg_catalog_document=d;gg_catalog_loaded=1;return 0;
}
__attribute__((constructor)) static void gg_catalog_register(void){
 if(gg_catalog_registered++)return;
 for(int i=0;i<GG_ITEM_COUNT;i++)gg_items[i].id=gg_items[i].name=gg_items[i].base=gg_items[i].image="";
 for(int i=0;i<GG_ROUTE_COUNT;i++)gg_routes[i].id=gg_routes[i].name="";
 for(int i=0;i<GG_SKILL_COUNT;i++)gg_skill_texts[i].name="";
 for(int i=0;i<GG_RECIPE_COUNT;i++)gg_recipes[i].gem="";
 for(int i=0;i<GG_GEM_COUNT;i++)gg_gem_codes[i]="";
 for(int i=0;i<GG_SOURCE_COUNT;i++)gg_sources[i].monster=gg_sources[i].area="";
 dm_derived_register(gg_catalog_load);
}
