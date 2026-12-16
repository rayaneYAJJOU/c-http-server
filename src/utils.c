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
        return FILL_STRING_BUFFER_ERR;
    }

    memset(buffer, 0, buffer_size);
    int res_bytes = snprintf(buffer, buffer_size, "%s", text);

    if (res_bytes < 0 || (size_t)res_bytes >= buffer_size) {
        puts("Failed to fill buffer.");
        return FILL_STRING_BUFFER_OVERFLOW;
    }

    return 0;
}

char *read_file_bytes(const char *filepath, size_t *out_size) {
    FILE *file = fopen(filepath, "rb");
    if (!file) {
        perror("Failed to open HTML file");
        return NULL;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    long file_size = ftell(file);
    if (file_size < 0) {
        fclose(file);
        return NULL;
    }
    rewind(file);

    char *buffer = malloc((size_t)file_size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    size_t bytes_read = fread(buffer, 1, (size_t)file_size, file);
    if (bytes_read != (size_t)file_size && ferror(file)) {
        free(buffer);
        fclose(file);
        return NULL;
    }

    buffer[bytes_read] = '\0';
    
    if (out_size) {
        *out_size = bytes_read;
    }

    fclose(file);
    return buffer;
}