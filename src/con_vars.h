#pragma once

// same but with cvars

struct ConVarInfo {
    ConVarInfo *next;
    char *convar;
    char *description;
};

class ConVars {
public:
    ConVars() {}
    void AddConVar(char *convar, char *value, char *description);
    static auto GetConVarFloat(char *convar) -> float;
    static auto GetConVarString(char *convar) -> char *;
    static void SetValue(char *convar, float value);
    void PrintHelp();

private:
    ConVarInfo *head_{nullptr};
};
