#include "pch.h"
#include <array>
#include "con_vars.h"
#include "snabbmakaroner.h"

// This is a near exact copy of Commands

void ConVars::AddConVar(char *convar, char *value, char *description) {
    char *prefixed_convar = new char[64];
    sprintf(prefixed_convar, "%s_%s", PLUGIN_PREFIX, convar);

    ENGINE.pfnRegisterVariable(prefixed_convar, value, 0);

    auto *cvar = new ConVarInfo();
    cvar->convar = prefixed_convar;
    cvar->description = description;

    if (head_ == nullptr) {
        head_ = cvar;
        return;
    }

    ConVarInfo *current = head_;

    while (current->next != nullptr) {
        current = current->next;
    }

    current->next = cvar;
}

auto ConVars::GetConVarFloat(char *convar) -> float {
    std::array<char, 64> prefixed_convar{};
    sprintf(prefixed_convar.data(), "%s_%s", PLUGIN_PREFIX, convar);
    return ENGINE.pfnGetCvarFloat(prefixed_convar.data());
}
auto ConVars::GetConVarString(char *convar) -> char * {
    std::array<char, 64> prefixed_convar{};
    sprintf(prefixed_convar.data(), "%s_%s", PLUGIN_PREFIX, convar);
    return ENGINE.pfnGetCvarString(prefixed_convar.data());
}
void ConVars::SetValue(char *convar, float value) {
    std::array<char, 64> prefixed_convar{};
    sprintf(prefixed_convar.data(), "%s_%s", PLUGIN_PREFIX, convar);
    ENGINE.Cvar_SetValue(prefixed_convar.data(), value);
}

void ConVars::PrintHelp() {
    ConVarInfo *current = head_;

    CONPRINTF("========================\r\n");
    while (current != nullptr) {
        CONPRINTF("%s \"%s\" - %s\n", current->convar, ENGINE.pfnGetCvarString(current->convar), current->description);

        current = current->next;
    }
    CONPRINTF("========================\r\n");
}
