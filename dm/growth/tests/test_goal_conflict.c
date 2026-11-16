#include "../dm_growth_ui.h"
#include "../../sync/dm_sync.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char other_device_id[] = "33333333333333333333333333333333";
static const char first_head[] = "11111111111111111111111111111111";
static const char changed_head[] = "22222222222222222222222222222222";
static enum gg_sync_availability network;
static int sync_clicks;
enum gg_sync_availability dm_growth_sync_availability(void){return network;}
void dm_growth_ui_sync(void){sync_clicks++;network=GG_SYNC_BUSY;}

typedef struct {
    cJSON *head, *ours, *other;
    int resolutions;
} fixture;

static cJSON *field(const cJSON *object, const char *key) {
    return cJSON_GetObjectItemCaseSensitive(object, key);
}

static cJSON *revision(const char *id, const cJSON *document) {
    cJSON *value = cJSON_CreateObject();
    cJSON_AddStringToObject(value, "id", id);
    cJSON_AddItemToObject(value, "document", cJSON_Duplicate(document, 1));
    return value;
}

static int request(void *opaque, const char *method, const char *path,
                   const cJSON *body, cJSON **reply) {
    fixture *f = opaque;
    *reply = cJSON_CreateObject();
    if (!strcmp(method, "GET")) {
        cJSON_AddNumberToObject(*reply, "schema", 1);
        cJSON_AddNumberToObject(*reply, "catalog", 1);
        cJSON_AddStringToObject(*reply, "game", DS_GAME);
        cJSON_AddItemToObject(*reply, "head", cJSON_Duplicate(f->head, 1));
        cJSON *conflicts = cJSON_AddArrayToObject(*reply, "conflicts");
        if (f->other) cJSON_AddItemToArray(conflicts, cJSON_Duplicate(f->other, 1));
        if (f->ours) cJSON_AddItemToArray(conflicts, cJSON_Duplicate(f->ours, 1));
        return 200;
    }
    const char *action = strrchr(path, '/');
    if (!strcmp(action, "/commit")) {
        assert(!f->ours);
        f->ours = revision(field(body, "operation")->valuestring, field(body, "document"));
        cJSON_AddStringToObject(*reply, "error", "conflict");
        cJSON_AddItemToObject(*reply, "head", cJSON_Duplicate(f->head, 1));
        cJSON_AddItemToObject(*reply, "conflict", cJSON_Duplicate(f->ours, 1));
        return 409;
    }
    assert(!strcmp(action, "/resolve"));
    cJSON *ids = field(body, "resolves");
    assert(cJSON_GetArraySize(ids) == 1);
    assert(!strcmp(cJSON_GetArrayItem(ids, 0)->valuestring, field(f->ours, "id")->valuestring));
    assert(!strcmp(field(body, "base")->valuestring, field(f->head, "id")->valuestring));
    cJSON_Delete(f->head);
    f->head = revision(field(body, "operation")->valuestring, field(body, "document"));
    cJSON_Delete(f->ours);
    f->ours = NULL;
    f->resolutions++;
    cJSON_AddItemToObject(*reply, "revision", cJSON_Duplicate(f->head, 1));
    return 201;
}

static void exercise(const char *choice, int legacy) {
    char path[] = "/private/tmp/d2r-guide-conflict-XXXXXX";
    assert(mkdtemp(path));
    cJSON *local = gg_document_new("ConflictTest", 1, 3, 0);
    gg_store *store = gg_store_open(path, local);
    fixture f = {.head = revision(first_head, local)};
    cJSON_SetNumberValue(field(field(f.head, "document"), "stage"), 1);
    cJSON_SetNumberValue(field(local, "stage"), 2);
    assert(!gg_store_edit(store, local, gg_store_generation(store)));
    assert(!gg_store_sync(store, request, &f));
    f.other = revision(other_device_id, local);
    cJSON_SetNumberValue(field(field(f.other, "document"), "stage"), 3);
    assert(!gg_store_sync(store, request, &f));
    gg_store_close(store);
    if (legacy) {
        char file[512];
        snprintf(file, sizeof file, "%s/%s.json", path, field(local, "profile")->valuestring);
        size_t size;
        unsigned char *bytes = ds_read(file, &size);
        assert(bytes);
        cJSON *journal = cJSON_ParseWithLength((char *)bytes, size);
        free(bytes);
        assert(journal);
        cJSON_DeleteItemFromObjectCaseSensitive(journal, "localConflict");
        char *text = cJSON_PrintUnformatted(journal);
        assert(!ds_write(file, text, strlen(text)));
        cJSON_free(text);
        cJSON_Delete(journal);
    }
    store = gg_store_open(path, local);
    assert(store);
    /* Even after the player edits again, resolve only the original operation. */
    cJSON_ReplaceItemInObjectCaseSensitive(local, "reminders", cJSON_CreateFalse());
    assert(!gg_store_edit(store, local, gg_store_generation(store)));

    gg_live live = {.character = {.valid = 1, .class_id = 1, .mode = 3}};
    dm_growth_ui_attach(store, &live);
    dm_growth_ui_open();
    dm_growth_ui_action("sync");
    network=GG_SYNC_READY;
    dm_growth_ui_tick();
    assert(dm_growth_ui_view()->count == 3);
    dm_growth_ui_action("sync-now");
    assert(!sync_clicks);
    dm_growth_ui_action("back");
    dm_growth_ui_action("sync");
    assert(!strcmp(dm_growth_ui_view()->buttons[0].action,"use-local"));
    dm_growth_ui_action(choice);
    const gg_ui_view *view = dm_growth_ui_view();
    assert(view->page == GG_UI_CONFIRM && !strcmp(view->buttons[view->selection].action, "back"));
    dm_growth_ui_action("back");
    assert(f.resolutions == 0);
    dm_growth_ui_action(choice);
    cJSON_SetValuestring(field(f.head, "id"), changed_head);
    assert(!gg_store_sync(store, request, &f));
    dm_growth_ui_action("confirm");
    cJSON *state = gg_store_view(store);
    assert(cJSON_IsNull(field(state, "pending")) && cJSON_IsTrue(field(state, "paused")));
    cJSON_Delete(state);

    dm_growth_ui_action(choice);
    uint64_t generation = gg_store_generation(store);
    assert(!gg_store_sync(store, request, &f));
    assert(gg_store_generation(store) == generation);
    dm_growth_ui_action("confirm");
    unsigned before_sync=dm_growth_ui_view()->generation;
    assert(!gg_store_sync(store, request, &f) && f.resolutions == 1);
    network=GG_SYNC_READY;
    dm_growth_ui_tick();
    assert(!strcmp(dm_growth_ui_view()->status, "dmGrowthSynced"));
    assert(dm_growth_ui_view()->generation!=before_sync&&dm_growth_ui_view()->selection==0);
    sync_clicks=0;
    dm_growth_ui_action("sync-now");
    assert(sync_clicks==1&&!dm_growth_ui_view()->buttons[0].enabled);
    assert(!strcmp(dm_growth_ui_view()->status,"dmSyncChecking"));
    dm_growth_ui_action("sync-now");
    assert(sync_clicks==1);
    network=GG_SYNC_READY;
    dm_growth_ui_tick();
    assert(dm_growth_ui_view()->buttons[0].enabled&&!strcmp(dm_growth_ui_view()->status,"dmGrowthSynced"));
    network=GG_SYNC_DISCONNECTED;
    dm_growth_ui_tick();
    assert(!dm_growth_ui_view()->buttons[0].enabled&&!strcmp(dm_growth_ui_view()->status,"dmSyncDisconnected"));
    sync_clicks=0;
    state = gg_store_view(store);
    assert(!strcmp(field(state, "status")->valuestring, "synced"));
    assert(field(field(state, "document"), "stage")->valueint == (!strcmp(choice, "use-local") ? 2 : 1));
    assert(cJSON_GetArraySize(field(state, "conflicts")) == 1);
    cJSON_Delete(state);
    dm_growth_ui_close();
    dm_growth_ui_attach(NULL, NULL);
    gg_store_close(store);
    cJSON_Delete(f.head);
    cJSON_Delete(f.other);
    cJSON_Delete(local);
    assert(!ds_remove(path));
}

int main(void) {
    exercise("use-local", 0);
    exercise("use-cloud", 1);
    puts("PASS: native goal conflict cancellation, changed/unchanged polls, both choices, and independent device conflicts");
    return 0;
}
