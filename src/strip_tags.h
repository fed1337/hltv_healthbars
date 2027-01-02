#pragma once

// Adds a tag to the linked list
void AddTag(char *tag);
// Clears the list
void ClearTags();
// func for stripping right before printing the names
void StripTags(char *buffer, size_t size, char *name);
