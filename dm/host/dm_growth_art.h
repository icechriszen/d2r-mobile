#pragma once
#include <stddef.h>

/* Original inventory sprite parameters, resolved from a temporary preview item.
   The preview never enters a player inventory or a save. No artwork is copied. */
typedef struct {
    float tint[4], range[6], hsv[4];
    int advanced;
} dm_growth_art;

int dm_growth_unique_art(const char *key, const char *image, dm_growth_art *out);
