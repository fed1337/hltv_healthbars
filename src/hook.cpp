#include "pch.h"
#include "dllmain.h"
#include "hook.h"
#include "hud_frame.h"
#include "hud_redraw.h"
#include "hud_vidinit.h"
#include "snabbmakaroner.h"

using pfn_glDeleteTextures = void(WINAPI *)(GLsizei n, const GLuint *textures);
pfn_glDeleteTextures original = nullptr;

void WINAPI Hook_glDeleteTextures(GLsizei n, const GLuint *textures) {
    for (int i = 0; i < n; i++) {
        CONPRINTF("Freeing texture %d\r\n", textures[i]);
    }
    original(n, textures);
}

void Hook() {
    g_pClient->HUD_Frame = hook_hud_frame;
    g_pClient->HUD_Redraw = Hook_HUD_Redraw;
    g_pClient->HUD_VidInit = Hook_HUD_VidInit;

    auto *offset = ModulePtr<DWORD>(g_hHW_DLL, g_dw_glDeleteTextures);
    original = reinterpret_cast<pfn_glDeleteTextures>(AddressPtr<void>(*offset));
    *offset = static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(&Hook_glDeleteTextures));
}

void Unhook() {
    g_pClient->HUD_Frame = CLIENT.HUD_Frame;
    g_pClient->HUD_Redraw = CLIENT.HUD_Redraw;
    g_pClient->HUD_VidInit = CLIENT.HUD_VidInit;

    *ModulePtr<DWORD>(g_hHW_DLL, g_dw_glDeleteTextures) =
            static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(original));
}
