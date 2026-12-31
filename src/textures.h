#pragma once

#include "pch.h"

struct HudTexture {
    unsigned int tex_id;
    int width;
    int height;
};

auto LoadTexture(char *file, int *width, int *height) -> unsigned int;
void DrawTexture(HudTexture texture, int x, int y, float alpha, int flags);

#define LOAD_TEXTURE(texture, filename) texture.tex_id = LoadTexture(filename, &(texture).width, &(texture).height)
