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

SCREENINFO g_ScreenInfo;

void LoadTimerIcon() {
    std::array<char, MAX_PATH> path{};
    _snprintf(path.data(), path.size(), "%stimer.png", g_szPluginPath);
    path[MAX_PATH - 1] = '\0';

    if (CHelpers::bFileExists(path.data())) {
        // Use your existing LOAD_TEXTURE macro
        LOAD_TEXTURE(g_HUD_Vars.timer_icon, path.data());

        if (g_HUD_Vars.timer_icon.texID == 0) {
            CONPRINTF("Failed to load timer texture at %s", path.data());
        }
    } else {
        CONPRINTF("Timer icon not found at %s", path.data());
    }
}

auto Hook_HUD_VidInit() -> int {
    // update screen width&height
    g_ScreenInfo.iSize = sizeof(g_ScreenInfo);
    ENGINE.pfnGetScreenInfo(&g_ScreenInfo);

    // reload fonts on next redraw
    g_bReinitializeFonts = true;
    LoadTimerIcon();
    const int ret = CLIENT.HUD_VidInit();
    InitializeSprites();
    return ret;
}
