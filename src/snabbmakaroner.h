#pragma once

#include "dllmain.h"

// dicks
#define CLIENT original_client
#define ENGINE original_engine
#define STUDIO studio_api
#define CONPRINT(pszMsg) engine_funcs->Con_Printf(pszMsg)
#define CONPRINTF(fmt, ...) engine_funcs->Con_Printf(fmt, __VA_ARGS__)
#define ARGC engine_funcs->Cmd_Argc()
#define ARGV engine_funcs->Cmd_Argv

#define PLUGIN_PREFIX "hltv"
