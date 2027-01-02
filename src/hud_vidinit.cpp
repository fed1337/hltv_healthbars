#include "pch.h"
#include <array>
#include "helpers.h"
#include "dllmain.h"
#include "hud_redraw.h"
#include "hud_vidinit.h"
#include "hud_globals.h"
#include "snabbmakaroner.h"
#include "sprite.h"
#include "textures.h"
#include "weapon_icons.h"

SCREENINFO screen_info;

void LoadTimerIcon() {
    std::array<char, MAX_PATH> path{};
    _snprintf(path.data(), path.size(), "%sicons/timer.png", plugin_path);
    path[MAX_PATH - 1] = '\0';

    if (Helpers::FileExists(path.data())) {
        // Use your existing LOAD_TEXTURE macro
        LOAD_TEXTURE(hud_vars.timer_icon, path.data());

        if (hud_vars.timer_icon.tex_id == 0) {
            CONPRINTF("Failed to load timer texture at %s", path.data());
        }
    } else {
        CONPRINTF("Timer icon not found at %s", path.data());
    }
}

auto HookHudVidInit() -> int {
    // update screen width&height
    screen_info.iSize = sizeof(screen_info);
    ENGINE.pfnGetScreenInfo(&screen_info);

    // reload fonts on next redraw
    reinitialize_fonts = true;
    LoadTimerIcon();
    const int ret = CLIENT.HUD_VidInit();
    InitializeSprites();
    LoadWeaponIcons();
    return ret;
}
