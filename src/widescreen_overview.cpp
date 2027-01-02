#include "pch.h"
#include "con_vars.h"
#include "dllmain.h"
#include "snabbmakaroner.h"
#include "widescreen_overview.h"

namespace {
    // Native spectator modes, see OBS_* in pm_shared.h
    constexpr int kMapFree = 5;
    constexpr int kMapChase = 6;

    // Camera distances and map image shape hardcoded in the client
    constexpr float kMapFreeDistance = 4096.F; // divided by the current map zoom
    constexpr float kMapChaseDistance = 1536.F;
    constexpr float kMapAspect = 4.F / 3.F;

    // Distance from the overview camera to its target, 0 if the overview is not active
    auto GetOverviewDistance() -> float {
        const int mode = *ModulePtr<int>(client_module, spectator_mode_offset);
        if (mode == kMapChase) {
            return kMapChaseDistance;
        }
        if (mode == kMapFree) {
            const float zoom = *ModulePtr<float>(client_module, map_zoom_offset);
            return zoom > 0.F ? kMapFreeDistance / zoom : 0.F;
        }
        return 0.F;
    }

    // The engine keeps the horizontal FOV, so a wide window crops the top and bottom of the 4:3 map.
    // Move the camera back until the full map height fits again.
    void FitOverviewToWindow(ref_params_s *pparams) {
        const int width = pparams->viewport[2];
        const int height = pparams->viewport[3];
        if (width <= 0 || height <= 0) {
            return;
        }

        const float scale = static_cast<float>(width) / static_cast<float>(height) / kMapAspect;
        if (scale <= 1.F) {
            return;
        }

        vec3_t forward;
        vec3_t right;
        vec3_t up;
        ENGINE.pfnAngleVectors(pparams->viewangles, forward, right, up);

        const float offset = GetOverviewDistance() * (scale - 1.F);
        for (int i = 0; i < 3; i++) {
            pparams->vieworg[i] -= forward[i] * offset;
        }
    }

    using GetScreenInfoFn = int (*)(SCREENINFO *);
    GetScreenInfoFn original_get_screen_info = nullptr;

    // The overview layer uses only the width/height ratio of this struct
    auto GetMapScreenInfo(SCREENINFO *info) -> int {
        const int result = original_get_screen_info(info);
        info->iWidth = 4;
        info->iHeight = 3;
        return result;
    }

    auto IsEnabled() -> bool {
        return client_module != nullptr && ConVars::GetConVarFloat("widescreen_overview") == 1.F;
    }
} // namespace

void HookCalcRefdef(ref_params_s *pparams) {
    // The client sets nextView for the inset window pass, so read it before the call.
    const bool main_view = pparams->nextView == 0;
    CLIENT.V_CalcRefdef(pparams);

    if (main_view && pparams->onlyClientDraw != 0 && IsEnabled()) {
        FitOverviewToWindow(pparams);
    }
}

// The client shapes the 4:3 map image by the screen aspect ratio, so on a widescreen the image is shrunk and
// shifted while the player icons stay at their true positions. Report a 4:3 screen while the overview is drawn.
void HookDrawNormalTriangles() {
    if (!IsEnabled()) {
        CLIENT.HUD_DrawNormalTriangles();
        return;
    }

    auto *slot = ModulePtr<GetScreenInfoFn>(client_module, client_get_screen_info_offset);
    original_get_screen_info = *slot;
    *slot = GetMapScreenInfo;
    CLIENT.HUD_DrawNormalTriangles();
    *slot = original_get_screen_info;
}
