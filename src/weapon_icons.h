#pragma once

// PNG icons from hltv_healthbars/icons. Any icon that is missing falls back to the stock sprite.
void LoadWeaponIcons();
void EnsureWeaponIconsLoaded();

// Maps a weapon model, kill message or overlay name to an icon name
auto ResolveWeaponIcon(const char *name) -> const char *;
auto DrawWeaponIcon(const char *icon, int x, int y, int height, bool mirrored, int r, int g, int b) -> bool;
