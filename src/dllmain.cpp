// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include <array>
#include "helpers.h"
#include "client_funcs.h"
#include "commands.h"
#include "dllmain.h"
#include "hook.h"
#include "hud_globals.h"
#include "positions.h"
#include "snabbmakaroner.h"
#include "sprite.h"
#include "user_messages.h"
#include "version.h"

// HLTV HUD
// Sk�ll
// http://www.gamedeception.net/threads/22277-Healthbars?p=163659#post163659


// === Globals ===
// Offsets
DWORD hltv_offset = 0x12B334; // client.dll (start of info arr)
DWORD spectator_mode_offset = 0xFCE00; // client.dll (g_iUser1)
DWORD map_zoom_offset = 0x11E658; // client.dll (gHUD.m_Spectator.m_mapZoom)
DWORD client_get_screen_info_offset = 0x121BD0; // client.dll (gEngfuncs.pfnGetScreenInfo)
DWORD command_list_offset = 0x326A48; // -|
DWORD user_messages_offset = 0x1AFF74; //  | (list head)
DWORD engine_offset = 0x166A98; // |
DWORD client_offset = 0x11FE320; //  | - hw.dll
DWORD studio_offset = 0x1829B8; // |
DWORD interface_offset = 0x182A7C; // -|
// OpenGL table
DWORD gl_delete_textures_offset = 0xA5DC2C; // hw.dll

HANDLE hw_module = nullptr;
HANDLE client_module = nullptr;

cl_enginefuncs_s original_engine;
cl_enginefuncs_s *engine_funcs;

cl_clientfuncs_s original_client;
cl_clientfuncs_s *client_funcs;

engine_studio_api_s *studio_api;
r_studio_interface_s *studio_interface;

HudGlobals hud_vars;
char plugin_path[MAX_PATH]; // NOLINT(modernize-avoid-c-arrays)
SpriteData *sprites = nullptr;

void InitializeHack();

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, // NOLINT(readability-identifier-naming)
                      LPVOID lpReserved) { // NOLINT(readability-identifier-naming)
    switch (ul_reason_for_call) {
        case DLL_PROCESS_ATTACH:
            CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(InitializeHack), nullptr, 0, nullptr);
            break;
        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
        case DLL_PROCESS_DETACH:
        default:
            break;
    }
    return TRUE;
}

void InitializeHack() {
    do {
        hw_module = GetModuleHandleA("hw.dll");
        client_module = GetModuleHandleA("client.dll");
        Sleep(10);
    } while (hw_module == nullptr);

    // get the Counter-Strike path
    std::array<char, 256> path{};
    int len = static_cast<int>(GetModuleFileNameA(nullptr, path.data(), static_cast<DWORD>(path.size())));
    path[len - 6] = 0; // remove "hl.exe"
    snprintf(plugin_path, sizeof(plugin_path), "%shltv_healthbars\\", path.data());

    // struct pointers
    engine_funcs = ModulePtr<cl_enginefuncs_s>(hw_module, engine_offset);
    client_funcs = ModulePtr<cl_clientfuncs_s>(hw_module, client_offset);
    studio_api = ModulePtr<engine_studio_api_s>(hw_module, studio_offset);
    studio_interface = *ModulePtr<r_studio_interface_s *>(hw_module, interface_offset); // engine keeps a pointer


    // copies for later calling the original functions from our hooked ones
    memcpy(&original_engine, engine_funcs, sizeof(original_engine));
    memcpy(&original_client, client_funcs, sizeof(original_client));

    // HLTV variables & positions
    // not sure if properly intialized, hence
    ZeroMemory(&hud_vars, sizeof(hud_vars));
    ZeroMemory(&positions, sizeof(positions));

    CONPRINTF(
            "\r\n================================================\r\nHLTV Health Bars Overlay v%s\r\n"
            "https://github.com/fed1337/hltv_healthbars\r\nFor help, type hltv_help\r\n"
            "================================================\r\n\r\n",
            HLTV_HEALTHBARS_VERSION);

    Hook(); // client functions
    HookUserMessages();
    RegisterCommands();
    LoadSprites();

    // TODO check if files actually exist
    if (!Helpers::DirectoryExists(plugin_path)) {
        CONPRINTF("** WARNING ** The plugin directory could not be found:\r\n");
        CONPRINTF("\"%s\"", plugin_path);
    }
}
