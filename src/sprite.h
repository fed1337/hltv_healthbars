#pragma once

#include "pch.h"

struct SpriteData {
    char sprite_name[64]; // NOLINT(modernize-avoid-c-arrays)
    int res;
    char sprite_file[64]; // NOLINT(modernize-avoid-c-arrays)
    wrect_t rc;
    HSPRITE sprite_handle; // not read from file
};

extern int sprite_count;

void LoadSprites();
void InitializeSprites();
auto GetSpriteIndex(char *sprite_name) -> int;
