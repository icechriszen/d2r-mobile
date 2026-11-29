#include "../dm_growth_ui.h"
#include "../../sync/dm_sync.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { NEF = 3, ETH = 4, TAL = 6 };

/* Keep data/localization keys visible in assertions. The native game tests
 * separately exercise the English translations from the real item tables. */
const char *dm_growth_text(const char *key) {
    if (!strcmp(key, "dmGrowthMaterialLine")) return "%s reserved=%d pending=%d";
    if (!strcmp(key, "dmGrowthRecipeFree")) return "free=%d required=%d";
    return key;
}

static void select_action(const char *action) {
    const gg_ui_view *view = dm_growth_ui_view();
    for (int i = 0; i < view->count; i++) {
        if (strcmp(view->buttons[i].action, action)) continue;
        assert(view->buttons[i].enabled);
        for (int moves = 0; view->selection != i && moves < view->count; ++moves)
            dm_growth_ui_select(view->selection < i ? 1 : -1);
        assert(view->selection == i);
        dm_growth_ui_action("activate");
        return;
    }
    fprintf(stderr, "Missing action %s on page %d\n", action, view->page);
    abort();
}

static void check_mode(int platform, int external, int width, int height) {
    char path[] = "/private/tmp/d2r-stealth-ui-XXXXXX";
    assert(mkdtemp(path));
    cJSON *document = gg_document_new("GuideTest", 1, 3, 0);
    assert(document);
    cJSON *goal = cJSON_CreateObject();
    cJSON_AddStringToObject(goal, "id", "stealth");
    cJSON_AddFalseToObject(goal, "done");
    cJSON_AddItemToArray(cJSON_GetObjectItemCaseSensitive(document, "goals"), goal);
    gg_store *store = gg_store_open(path, document);
    assert(store);
    gg_live live = {0};
    live.character.valid = 1;
    live.character.class_id = 1;
    live.character.mode = 3;
    live.character.level = 2;
    live.inventory.covered = 1u << GG_BAG;
    live.inventory.rune[GG_BAG][TAL] = 1;
    dm_growth_set_display(platform, external, width, height);
    assert(dm_growth_mobile_layout() == (platform != GG_PLATFORM_MAC && !external));
    dm_growth_ui_attach(store, &live);
    dm_growth_ui_open();
    select_action("goals");
    select_action("item:stealth");
    select_action("materials");
    const gg_ui_view *view = dm_growth_ui_view();
    assert(view->page == GG_UI_MATERIAL_ITEM);
    assert(strstr(view->left, "dmGrowthInventoryPartial"));
    assert(strstr(view->left, "r05 reserved=0 pending=1"));
    assert(strstr(view->left, "r07 reserved=1 pending=0"));

    live.inventory.observed |= 1u << GG_SHARED;
    live.inventory.rune[GG_SHARED][ETH] = 1;
    dm_growth_ui_attach(store, &live);
    dm_growth_ui_tick();
    assert(strstr(view->left, "r05 reserved=1 pending=0"));
    live.inventory.rune[GG_SHARED][ETH] = 0;
    live.inventory.rune[GG_BAG][ETH] = 1;
    dm_growth_ui_attach(store, &live);
    dm_growth_ui_tick();
    assert(strstr(view->left, "r05 reserved=1 pending=0"));

    select_action("recipe");
    select_action("recipe:4");
    assert(view->page == GG_UI_RECIPE_DETAIL && strstr(view->left, "3 r04 → r05"));
    assert(strstr(view->left, "dmGrowthRecipeMissing"));
    live.inventory.rune[GG_BAG][NEF] = 3;
    dm_growth_ui_attach(store, &live);
    dm_growth_ui_tick();
    assert(strstr(view->left, "free=3 required=3"));
    assert(strstr(view->left, "dmGrowthRecipeReady"));
    for (int i = 0; i < 3; i++) dm_growth_ui_action("back");
    select_action("obtain");
    assert(view->page == GG_UI_OBTAIN && strstr(view->left, "dmGrowthCountess"));
    assert(strstr(view->left, "dmGrowthLaterAreas"));
    dm_growth_ui_close();
    dm_growth_ui_attach(NULL, NULL);
    gg_store_close(store);
    cJSON_Delete(document);
    assert(!ds_remove(path));
}

int main(void) {
    check_mode(GG_PLATFORM_MAC, 0, 1280, 720);
    check_mode(GG_PLATFORM_IOS, 0, 2622, 1206);
    check_mode(GG_PLATFORM_ANDROID, 0, 2400, 1080);
    check_mode(GG_PLATFORM_IOS, 1, 1920, 1080);
    check_mode(GG_PLATFORM_ANDROID, 1, 1920, 1080);
    puts("PASS: Stealth material, recipe and source navigation in five platform/display configurations");
    return 0;
}
