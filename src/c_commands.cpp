#include "pch.h"
#include "c_commands.h"
#include "dllmain.h"
#include "snabbmakaroner.h"

void Commands::AddCommand(char *command, char *description, void *command_fn) {
    const size_t name_size = 64;
    auto *prefixed_command = new char[name_size];
    snprintf(prefixed_command, name_size, "%s_%s", PLUGIN_PREFIX, command);

    ENGINE.pfnAddCommand(prefixed_command, static_cast<void (*)()>(command_fn));

    auto *cmd = new CommandInfo();
    cmd->command = prefixed_command;
    cmd->description = description;

    if (head_ == nullptr) {
        head_ = cmd;
        return;
    }

    CommandInfo *current = head_;

    while (current->next != nullptr) {
        current = current->next;
    }

    current->next = cmd;
}

void Commands::PrintHelp() {
    CommandInfo *current = head_;

    CONPRINTF("========================\r\n");
    while (current != nullptr) {
        CONPRINTF("%s - %s\n", current->command, current->description);

        current = current->next;
    }
    CONPRINTF("========================\r\n");
}

// Not even the actual size, but it's linked so w/e
struct CommandNode {
    CommandNode *next;
    char *command;
    void *command_fn;
    // more stuff here
};

auto Commands::HookCommand(char *command, void *command_fn) -> void * {
    CommandNode *list = *ModulePtr<CommandNode *>(hw_module, command_list_offset);

    while (list != nullptr) {
        if (strcmp(list->command, command) == 0) {
            void *ret = list->command_fn;
            list->command_fn = command_fn;
            return ret;
        }
        list = list->next;
    }

    return nullptr;
}
