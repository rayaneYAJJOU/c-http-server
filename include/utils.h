#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

char *duplicate_string(const char *source);
int fill_string_buffer(char *buffer, size_t buffer_size, const char *text);

#endif