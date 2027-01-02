#pragma once

#include "pch.h"
#include "client_funcs.h"
#include "hud_globals.h"
#include "sprite.h"

extern DWORD hltv_offset;
extern DWORD spectator_mode_offset;
extern DWORD map_zoom_offset;
extern DWORD client_get_screen_info_offset;
extern DWORD command_list_offset;
extern DWORD user_messages_offset;
extern DWORD engine_offset;
extern DWORD client_offset;
extern DWORD studio_offset;
extern DWORD interface_offset;
extern DWORD gl_delete_textures_offset;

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

extern HANDLE hw_module;
extern HANDLE client_module;

extern cl_enginefuncs_s original_engine;
extern cl_enginefuncs_s *engine_funcs;

extern cl_clientfuncs_s original_client;
extern cl_clientfuncs_s *client_funcs;

extern engine_studio_api_s *studio_api;
extern r_studio_interface_s *studio_interface;

extern HudGlobals hud_vars;
extern char plugin_path[MAX_PATH]; // NOLINT(modernize-avoid-c-arrays)

extern SpriteData *sprites;
