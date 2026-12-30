#pragma once

#include "pch.h"
#include "client_funcs.h"
#include "hud_globals.h"
#include "sprite.h"

extern DWORD g_dwHLTV;
extern DWORD g_dwCommandList;
extern DWORD g_dwUserMessages;
extern DWORD g_dwEngine;
extern DWORD g_dwClient;
extern DWORD g_dwStudio;
extern DWORD g_dwInterface;
extern DWORD g_dw_glDeleteTextures;

// 4554 stores engine tables at module+offset. Keep the integer address math.
template<typename T>
inline T *ModulePtr(HANDLE module, DWORD offset) {
    const auto base = reinterpret_cast<std::uintptr_t>(module);
    return reinterpret_cast<T *>(base + offset); // NOLINT(performance-no-int-to-ptr)
}

template<typename T>
inline T *AddressPtr(DWORD address) {
    return reinterpret_cast<T *>(static_cast<std::uintptr_t>(address)); // NOLINT(performance-no-int-to-ptr)
}

extern HANDLE g_hHW_DLL;
extern HANDLE g_hClient;

extern cl_enginefuncs_s g_oEngine;
extern cl_enginefuncs_s *g_pEngine;

extern cl_clientfuncs_s g_oClient;
extern cl_clientfuncs_s *g_pClient;

extern engine_studio_api_s *g_pStudio;
extern r_studio_interface_s *g_pInterface;

extern hud_globals_s g_HUD_Vars;
extern char g_szPluginPath[MAX_PATH];

extern sprite_data_s *g_Sprites;

extern char **g_pszPlayerNames;
