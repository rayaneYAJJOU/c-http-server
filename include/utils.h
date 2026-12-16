#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

#define FILL_STRING_BUFFER_ERR 1
#define FILL_STRING_BUFFER_OVERFLOW 2

char *duplicate_string(const char *source);
int fill_string_buffer(char *buffer, size_t buffer_size, const char *text);
char *read_file_bytes(const char *filepath, size_t *out_size);

#endif