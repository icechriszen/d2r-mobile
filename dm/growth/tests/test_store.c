#include "../dm_growth_store.h"
#include "../../sync/dm_sync.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static const cJSON *get(const cJSON *v,const char *k){return cJSON_GetObjectItemCaseSensitive(v,k);}
static void put(cJSON *o,const char *k,cJSON *v){cJSON_DeleteItemFromObjectCaseSensitive(o,k);cJSON_AddItemToObject(o,k,v);}
static cJSON *head;static int during,fail;static gg_store *current;
static int request(void *ctx,const char *method,const char *path,const cJSON *body,cJSON **reply){
 (void)ctx;(void)path;*reply=cJSON_CreateObject();if(!strcmp(method,"GET")){cJSON_AddNumberToObject(*reply,"schema",1);cJSON_AddNumberToObject(*reply,"catalog",1);cJSON_AddStringToObject(*reply,"game",DS_GAME);put(*reply,"head",head?cJSON_Duplicate(head,1):cJSON_CreateNull());cJSON_AddArrayToObject(*reply,"conflicts");return 200;}
 cJSON_Delete(head);head=cJSON_CreateObject();put(head,"id",cJSON_Duplicate(get(body,"operation"),1));put(head,"document",cJSON_Duplicate(get(body,"document"),1));
 if(during){during=0;cJSON *v=gg_store_view(current),*d=cJSON_Duplicate(get(v,"document"),1);put(d,"stage",cJSON_CreateNumber(3));assert(!gg_store_edit(current,d,(uint64_t)get(v,"generation")->valuedouble));cJSON_Delete(v);cJSON_Delete(d);}
 if(fail){fail=0;return -1;}put(*reply,"revision",cJSON_Duplicate(head,1));return 201;
}
int main(void){char path[]="/private/tmp/d2r-guide-store-XXXXXX";assert(mkdtemp(path));cJSON *d=gg_document_new("Hero",1,3,0);assert(d);current=gg_store_open(path,d);assert(current);
 cJSON *v=gg_store_view(current);put(d,"stage",cJSON_CreateNumber(1));assert(!gg_store_edit(current,d,(uint64_t)get(v,"generation")->valuedouble));cJSON_Delete(v);
 during=1;assert(!gg_store_sync(current,request,NULL));v=gg_store_view(current);assert(get(get(v,"document"),"stage")->valueint==3);assert(cJSON_IsTrue(get(v,"dirty")));cJSON_Delete(v);
 fail=1;assert(gg_store_sync(current,request,NULL)<0);v=gg_store_view(current);const cJSON *body=get(get(v,"pending"),"body");char operation[33];snprintf(operation,sizeof operation,"%s",get(body,"operation")->valuestring);cJSON_Delete(v);gg_store_close(current);
 current=gg_store_open(path,d);assert(current);assert(!gg_store_sync(current,request,NULL));v=gg_store_view(current);assert(!strcmp(get(v,"base")->valuestring,operation));assert(!cJSON_IsTrue(get(v,"dirty")));cJSON_Delete(v);gg_store_close(current);
 char filename[2048];snprintf(filename,sizeof filename,"%s/%s.json",path,get(d,"profile")->valuestring);assert(!ds_write(filename,"{damaged",8));assert(!gg_store_open(path,d));size_t n;unsigned char *bytes=ds_read(filename,&n);assert(bytes&&n==8&&!memcmp(bytes,"{damaged",8));free(bytes);
 assert(!unlink(filename));assert(!symlink("/private/tmp",filename));assert(!gg_store_open(path,d));assert(!ds_remove(path));cJSON_Delete(head);cJSON_Delete(d);puts("PASS: edits during upload, durable replay, malformed journal and symlink rejection");return 0;}
