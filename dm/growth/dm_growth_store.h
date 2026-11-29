/* Goal/template persistence is separate from character saves. No credentials here. */
#pragma once
#include <stddef.h>
typedef struct gg_store gg_store;
/* Resolve the trusted app save directory before adding our no-follow journal tree. */
int gg_store_root(const char *save,const char *account,char *out,size_t capacity);
/* Device-local presentation preferences, excluded from the synced document. */
int gg_store_points_enabled(gg_store *store,int attributes);
int gg_store_points_toggle(gg_store *store,int attributes);
#include "../sync/vendor/cJSON.h"
#include <stdint.h>
/* Owned JSON. Canonical character key is shared by all platform normalizers. */
cJSON *gg_document_new(const char *name,int class_id,int mode,int hardcore);
int gg_document_valid(const cJSON *document);
/* root must be a dedicated app-owned, account-scoped directory outside DM_SAVE. */
gg_store *gg_store_open(const char *root,const cJSON *initial);
void gg_store_close(gg_store *store); /* Only after the queued worker has finished. */
uint64_t gg_store_generation(gg_store *store);
cJSON *gg_store_view(gg_store *store); /* Owned snapshot, includes generation and state. */
int gg_store_edit(gg_store *store,const cJSON *document,uint64_t expected_generation);
/* Selection is an explicit complete document; expected head + generation prevents stale choices. */
int gg_store_resolve(gg_store *store,const cJSON *document,uint64_t generation,const char *head);
typedef int (*gg_request)(void *ctx,const char *method,const char *route,const cJSON *body,cJSON **out);
/* Background only. UI edits stay responsive during network operations. */
int gg_store_sync(gg_store *store,gg_request request,void *context);
