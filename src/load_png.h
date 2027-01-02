#pragma once

auto LoadPngTexture(const char *filename, int *width, int *height) -> unsigned int;

// Loads into a texture ID chosen by the caller instead of a generated one
auto LoadPngTextureAs(const char *filename, int *width, int *height, unsigned int texture_id) -> bool;
