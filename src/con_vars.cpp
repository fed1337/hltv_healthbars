#include "pch.h"
#include <array>
#include "con_vars.h"
#include "snabbmakaroner.h"

// This is a near exact copy of CCommands

void CConVars::addConVar(char *szConVar, char *szValue, char *szDescription) {
    char *szPrefixedConVar = new char[64];
    sprintf(szPrefixedConVar, "%s_%s", PLUGIN_PREFIX, szConVar);

    ENGINE.pfnRegisterVariable(szPrefixedConVar, szValue, 0);

    auto *cvar = new conVarInfo_s();
    cvar->szConVar = szPrefixedConVar;
    cvar->szDescription = szDescription;

    if (head == nullptr) {
        head = cvar;
        return;
    }

    conVarInfo_s *current = head;

    while (current->pNext != nullptr) {
        current = current->pNext;
    }

    current->pNext = cvar;
}

auto CConVars::getConVarFloat(char *szConVar) -> float {
    std::array<char, 64> szPrefixedConVar{};
    sprintf(szPrefixedConVar.data(), "%s_%s", PLUGIN_PREFIX, szConVar);
    return ENGINE.pfnGetCvarFloat(szPrefixedConVar.data());
}
auto CConVars::getConVarString(char *szConVar) -> char * {
    std::array<char, 64> szPrefixedConVar{};
    sprintf(szPrefixedConVar.data(), "%s_%s", PLUGIN_PREFIX, szConVar);
    return ENGINE.pfnGetCvarString(szPrefixedConVar.data());
}
void CConVars::setValue(char *szConVar, float value) {
    std::array<char, 64> szPrefixedConVar{};
    sprintf(szPrefixedConVar.data(), "%s_%s", PLUGIN_PREFIX, szConVar);
    ENGINE.Cvar_SetValue(szPrefixedConVar.data(), value);
}

void CConVars::printHelp() {
    conVarInfo_s *current = head;

    CONPRINTF("========================\r\n");
    while (current != nullptr) {
        CONPRINTF("%s \"%s\" - %s\n", current->szConVar, ENGINE.pfnGetCvarString(current->szConVar),
                  current->szDescription);

        current = current->pNext;
    }
    CONPRINTF("========================\r\n");
}
