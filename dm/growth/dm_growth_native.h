#pragma once
#include "dm_growth_core.h"
typedef struct {
 gg_character character;
 char name[64];int hardcore;
 gg_skill skills[GG_MAX_SKILLS];size_t skill_count;
 gg_inventory inventory;
 int skill_bonus[GG_MAX_SKILLS];
} gg_live;
/* Game main thread only; all data copied out. No retained game pointers. */
int dm_growth_sample(gg_live *out);
void dm_growth_inventory(gg_inventory *out,const char *name);
int dm_growth_pouch(const char *name,int counts[GG_RUNES],int gems[GG_GEMS],unsigned *generation);
