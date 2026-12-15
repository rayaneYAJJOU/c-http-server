#include "utils.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

char *duplicate_string(const char *source) {
    if (source == NULL) {
        puts("Cannot duplicate NULL source.");
        return NULL;
    }

    size_t source_len = strlen(source);

    if (source_len == SIZE_MAX) {
        puts("Cannot duplicate maximum size string.");
        return NULL;
    }

    char *copy = malloc(source_len + 1);
    if (copy == NULL) {
        puts("Could not allocate memory for string copy.");
        return NULL;
    }

    memcpy(copy, source, source_len + 1);

    return copy;
}

int fill_string_buffer(char *buffer, size_t buffer_size, const char *text) {
    if (buffer == NULL || text == NULL || buffer_size == 0) {
        puts("Cannot fill empty buffer or fill with empty text.");
        return 1;
    }

    memset(buffer, 0, buffer_size);
    int res_bytes = snprintf(buffer, buffer_size, "%s", text);

    if (res_bytes < 0 || (size_t)res_bytes >= buffer_size) {
        puts("Failed to fill buffer.");
        return 1;
    }

    return 0;
}