#include "pch.h"
#include "strip_tags.h"

struct Tag {
    Tag *next;
    char *text;
};

Tag *head = nullptr;

// Strip tag
void AddTag(char *tag) {
    const size_t tag_size = 64;
    char *stored_tag = new char[tag_size];
    snprintf(stored_tag, tag_size, "%s", tag);

    auto *node = new Tag();
    node->text = stored_tag;

    if (head == nullptr) {
        head = node;
        return;
    }

    Tag *current = head;

    while (current->next != nullptr) {
        current = current->next;
    }

    current->next = node;
}

void RemoveSubstring(char *buffer, char *text, char *substr) {
    char *match = strstr(text, substr);
    if (match == nullptr) {
        return; // Always check if tag exists
    }

    int start = static_cast<int>(match - text);
    int sub_len = static_cast<int>(strlen(substr));
    int str_len = static_cast<int>(strlen(text)); // <--- Need this

    int new_str_len = 0;
    for (int i = 0; i < str_len; i++) { // Loop through the WHOLE name
        if (i < start || i >= start + sub_len) {
            buffer[new_str_len] = text[i];
            new_str_len++;
        }
    }
    buffer[new_str_len] = '\0';
}

void StripTags(char *buffer, size_t size, char *name) {
    Tag *current = head;

    snprintf(buffer, size, "%s", name);
    while (current != nullptr) {
        RemoveSubstring(buffer, buffer, current->text);
        current = current->next;
    }
}

void ClearTags() {
    Tag *current = head;

    while (current != nullptr) {
        Tag *temp = current;
        current = current->next;
        delete temp->text;
        delete temp;
    }
    head = nullptr;
}
