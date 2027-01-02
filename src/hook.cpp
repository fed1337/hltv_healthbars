#include "pch.h"
#include "dllmain.h"
#include "hook.h"
#include "hud_frame.h"
#include "hud_redraw.h"
#include "hud_vidinit.h"
#include "snabbmakaroner.h"
#include "wallhack.h"
#include "widescreen_overview.h"

using GlDeleteTexturesFn = void(WINAPI *)(GLsizei n, const GLuint *textures);
GlDeleteTexturesFn original = nullptr;

void WINAPI HookGlDeleteTextures(GLsizei n, const GLuint *textures) {
    for (int i = 0; i < n; i++) {
        CONPRINTF("Freeing texture %d\r\n", textures[i]);
    }
    original(n, textures);
}

void Hook() {
    client_funcs->HUD_Frame = HookHudFrame;
    client_funcs->HUD_Redraw = HookHudRedraw;
    client_funcs->HUD_VidInit = HookHudVidInit;
    client_funcs->V_CalcRefdef = HookCalcRefdef;
    client_funcs->HUD_DrawNormalTriangles = HookDrawNormalTriangles;
    HookStudioDrawPlayer();

    auto *offset = ModulePtr<DWORD>(hw_module, gl_delete_textures_offset);
    original = reinterpret_cast<GlDeleteTexturesFn>(AddressPtr<void>(*offset));
    *offset = static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(&HookGlDeleteTextures));
}
