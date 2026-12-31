#pragma once

// just keeps track of added commands for printing a listing in console
// EDITED to work with XOR'd strings
using CommandFn = int (*)(void);

struct CommandInfo {
    CommandInfo *next;
    char *command;
    char *description;
};

class Commands {
public:
    Commands() {}
    void AddCommand(char *command, char *description, void *command_fn);
    void PrintHelp();
    static auto HookCommand(char *command, void *command_fn) -> void *;

private:
    CommandInfo *head_{nullptr};
};
