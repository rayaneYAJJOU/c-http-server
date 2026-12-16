#include "http.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

struct HttpBody {
    unsigned char *data;
    size_t size;
    size_t capacity;
};

struct HttpHeader {
    char *key;
    char *value;
};

struct HttpHeaders {
    HttpHeader *headers;
    size_t count;
    size_t capacity;
};

// HttpBody

void free_http_body(HttpBody *body) {
    if (body == NULL) {
        return;
    }

    free(body->data);
    free(body);
}

HttpBody *http_body_init(const unsigned char *data, size_t data_size) {
    if (data == NULL && data_size > 0) {
        puts("Cannot initialize HttpBody struct with NULL data.");
        return NULL;
    }

    if (data_size == SIZE_MAX) {
        puts("data_size reached SIZE_MAX.");
        return NULL;
    }

    HttpBody *body = calloc(1, sizeof(*body));
    if (body == NULL) {
        puts("Failed to allocate memory for HttpBody struct.");
        return NULL;
    }

    size_t initial_cap = data_size > BODY_INITIAL_CAPACITY ? data_size : BODY_INITIAL_CAPACITY;

    body->data = malloc(initial_cap + 1);
    if (body->data == NULL) {
        puts("Failed to allocate memory for HttpBody data.");
        free_http_body(body);
        return NULL;
    }

    if (data_size > 0) {
        memcpy(body->data, data, data_size);
    }

    body->data[data_size] = '\0';
    body->size = data_size;
    body->capacity = initial_cap;

    return body;
}

int http_body_append(HttpBody *body, const unsigned char *data, size_t data_size) {
    if (body == NULL) {
        puts("HttpBody struct is NULL.");
        return 1;
    }

    if (data == NULL && data_size > 0) {
        puts("Cannot initialize HttpBody struct with NULL data.");
        return 1;
    }

    if (body->size > SIZE_MAX - 1 || data_size > SIZE_MAX - body->size) {
        puts("HttpBody size overflow.");
        return 1;
    }

    size_t new_size = body->size + data_size;
    size_t new_capacity = body->capacity;

    if (new_size > new_capacity) {
        if (new_capacity == 0) {
            new_capacity = 1;
        }

        while (new_capacity < new_size) {
            if (new_capacity > (SIZE_MAX - 1) / 2) {
                new_capacity = new_size;
                break;
            }

            new_capacity *= 2;
        }

        unsigned char *data_buffer = realloc(body->data, new_capacity + 1);
        if (data_buffer == NULL) {
            puts("Failed to reallocate HttpBody data.");
            return 1;
        }

        body->data = data_buffer;
        body->capacity = new_capacity;
    }

    if (data_size > 0) {
        memcpy(body->data + body->size, data, data_size);
    }

    body->data[new_size] = '\0';
    body->size = new_size;

    return 0;
}

// HttpHeaders

void free_http_headers(HttpHeaders *headers) {
    if (headers == NULL) {
        return;
    }

    for (size_t i = 0; i < headers->count; i++) {
        free(headers->headers[i].key);
        free(headers->headers[i].value);
    }

    free(headers->headers);
    free(headers);
}

HttpHeaders *http_headers_init(const HttpHeader *header_arr, size_t headers_count) {
    if (header_arr == NULL && headers_count > 0) {
        puts("Cannot initialize HttpHeaders with NULL header array.");
        return NULL;
    }

    if (headers_count > MAX_HEADERS) {
        printf("Exceed amount of headers allowed %zu > %d", headers_count, MAX_HEADERS);
        return NULL;
    }

    HttpHeaders *headers = calloc(1, sizeof(*headers));
    if (headers == NULL) {
        puts("Failed to allocate memory for HttpHeaders struct.");
        return NULL;
    }

    size_t initial_cap = headers_count > HEADERS_INITIAL_CAPACITY ? headers_count : HEADERS_INITIAL_CAPACITY;

    headers->headers = calloc(initial_cap, sizeof(*headers->headers));
    if (headers->headers == NULL) {
        puts("Failed to allocate memory for HttpHeaders headers.");
        free_http_headers(headers);
        return NULL;
    }
    headers->capacity = initial_cap;

    for (size_t i = 0; i < headers_count; i++) {
        headers->count++;

        if (header_arr[i].key == NULL || header_arr[i].value == NULL) {
            puts("Cannot get key value pair from header array for HttpHeaders struct");
            free_http_headers(headers);
            return NULL;
        }

        headers->headers[i].key = duplicate_string(header_arr[i].key);
        if (headers->headers[i].key == NULL) {
            puts("Failed to duplicate key string for HttpHeaders struct.");
            free_http_headers(headers);
            return NULL;
        }
        
        headers->headers[i].value = duplicate_string(header_arr[i].value);
        if (headers->headers[i].value == NULL) {
            puts("Failed to duplicate value string for HttpHeaders struct.");
            free_http_headers(headers);
            return NULL;
        }
    }

    return headers;
}

int http_headers_add(HttpHeaders *headers, const HttpHeader header) {
    if (headers == NULL) {
        puts("HttpHeaders struct is NULL, cannot add headers.");
        return 1;
    }

    if (header.key == NULL || header.value == NULL) {
        puts("Invalid header: key or value is NULL.");
        return 1;
    }

    if (headers->capacity >= MAX_HEADERS) {
        puts("HttpHeaders struct reached max headers capacity.");
        return 1;
    }

    if (headers->count == headers->capacity) {
        size_t new_capacity;

        if (headers->capacity == 0) {
            new_capacity = HEADERS_INITIAL_CAPACITY;
        } else {
            if (headers->capacity > MAX_HEADERS / 2) {
                new_capacity = MAX_HEADERS;
            } else {
                new_capacity = headers->capacity * 2;
            }
        }

        if (new_capacity > MAX_HEADERS) {
            new_capacity = MAX_HEADERS;
        }

        HttpHeader *header_arr = realloc(headers->headers, new_capacity * sizeof(*headers->headers));
        if (header_arr == NULL) {
            puts("Failed to allocate memory for HttpHeader array for HttpHeaders struct.");
            return 1;
        }

        headers->headers = header_arr;
        headers->capacity = new_capacity;
    }

    size_t index = headers->count;
    
    headers->headers[index].key = NULL;
    headers->headers[index].value = NULL;

    headers->headers[index].key = duplicate_string(header.key);
    if (headers->headers[index].key == NULL) {
        puts("Failed to duplicate header key string to add it to HttpHeaders struct.");
        free(headers->headers[index].key);
        return 1;
    }

    headers->headers[index].value = duplicate_string(header.value);
    if (headers->headers[index].value == NULL) {
        puts("Failed to duplicate header value string to add it to HttpHeaders struct.");
        free(headers->headers[index].value);
        return 1;
    }

    headers->count++;

    return 0;
}

// HttpRequest & HttpResponse

HttpRequest *http_request_init(const char *method_string, const char *target, const char *version, HttpHeaders *headers, HttpBody *body) {
    if (method_string == NULL || target == NULL || version == NULL || headers == NULL) {
        puts("Cannot initialize HttpRequest struct because one of the arguments is empty.");
        return NULL;
    }

    HttpRequest *request = calloc(1, sizeof(*request));
    if (request == NULL) {
        puts("Failed to allocate memory for HttpRequest struct");
        return NULL;
    }

    request->method_string = duplicate_string(method_string);
    if (request->method_string == NULL) {
        puts("Failed to duplicate method string for HttpRequest struct.");
        free_http_request(request);
        return NULL;
    }

    request->target = duplicate_string(target);
    if (request->target == NULL) {
        puts("Failed to duplicate target string for HttpRequest struct.");
        free_http_request(request);
        return NULL;
    }

    request->version = duplicate_string(version);
    if (request->version == NULL) {
        puts("Failed to duplicate version string for HttpRequest struct.");
        free_http_request(request);
        return NULL;
    }

    request->method = get_request_method(method_string);

    HttpBody *request_body = http_body_init(body->data, body->size);
    if (request_body == NULL) {
        puts("Failed to initiate HttpBody struct for HttpRequest struct.");
        free_http_request(request);
        return NULL;
    }
    request->body = request_body;

    HttpHeaders *request_headers = http_headers_init(headers->headers, headers->count);
    if (request_headers == NULL) {
        puts("Failed to initiate HttpHeaders struct for HttpRequest struct.");
        free_http_request(request);
        return NULL;
    }
    request->headers = request_headers;

    return request;
}

HttpResponse *http_response_init(const char *code_string, HttpHeaders *headers, HttpBody *body) {
    if (code_string == NULL || headers == NULL || body == NULL) {
        puts("Cannot initialize HttpResponse struct because one of the arguments is empty.");
        return NULL;
    }

    HttpResponse *response = calloc(1, sizeof(*response));
    if (response == NULL) {
        puts("Failed to allocate memory for HttpResponse struct.");
        return NULL;
    }

    response->code_string = duplicate_string(code_string);
    if (response->code_string == NULL) {
        puts("Failed to duplicate code string for HttpResponse struct.");
        free_http_response(response);
        return NULL;
    }

    response->code = get_status_code(code_string);

    HttpBody *response_body = http_body_init(body->data, body->size);
    if (response_body == NULL) {
        puts("Failed to initiate HttpBody struct for HttpResponse struct.");
        free_http_response(response);
        return NULL;
    }
    response->body = response_body;

    HttpHeaders *response_headers = http_headers_init(headers->headers, headers->count);
    if (response_headers == NULL) {
        puts("Failed to initiate HttpHeaders struct for HttpResponse struct.");
        free_http_response(response);
        return NULL;
    }
    response->headers = response_headers;

    return response;
}

void free_http_request(HttpRequest *request) {
    if (request == NULL) {
        return;
    }

    free(request->method_string);
    free(request->target);
    free(request->version);
    free_http_body(request->body);
    free_http_headers(request->headers);
    free(request);
}

void free_http_response(HttpResponse *response) {
    if (response == NULL) {
        return;
    }

    free(response->code_string);
    free_http_body(response->body);
    free_http_headers(response->headers);
    free(response);
}

int parse_status_code(HttpStatusCode code, char *buffer, size_t buffer_size) {
    if (buffer == NULL || buffer_size == 0) {
        puts("Cannot set status code for empty buffer.");
        return 1;
    }

    const char *status_code = NULL;

    switch (code) {
        case HTTP_OK:
            status_code = "200 OK";
            break;
        case HTTP_FOUND:
            status_code = "302 Found";
            break;
        case HTTP_BAD_REQUEST:
            status_code = "400 Bad Request";
            break;
        case HTTP_FORBIDDEN:
            status_code = "403 Forbidden";
            break;
        case HTTP_NOT_FOUND:
            status_code = "404 Not Found";
            break;
        case HTTP_METHOD_NOT_ALLOWED:
            status_code = "405 Method Not Allowed";
            break;
        case HTTP_URI_TOO_LONG:
            status_code = "414 URI Too Long";
            break;
        case HTTP_REQUEST_HEADER_FIELD_TOO_LARGE:
            status_code = "431 Request Header Field Too Large";
            break;
        case HTTP_INTERNAL_SERVER_ERROR:
            status_code = "500 Internal Server Error";
            break;
        case HTTP_HTTP_VERSION_NOT_SUPPORTED:
            status_code = "505 HTTP Version Not Supported";
            break;
        case HTTP_CODE_UNKNOWN:
        default:
            puts("Could not parse status code.");
            return 1;
    }

    return fill_string_buffer(buffer, buffer_size, status_code);
}

HttpStatusCode get_status_code(const char *code) {
    if (code == NULL) {
        puts("Cannot get code from empty string.");
        return HTTP_CODE_UNKNOWN;
    }

    if (strcmp(code, "200") == 0) {
        return HTTP_OK;
    } else if (strcmp(code, "302") == 0) {
        return HTTP_FOUND;
    } else if (strcmp(code, "400") == 0) {
        return HTTP_BAD_REQUEST;
    } else if (strcmp(code, "403") == 0) {
        return HTTP_FORBIDDEN;
    } else if (strcmp(code, "404") == 0) {
        return HTTP_NOT_FOUND;
    } else if (strcmp(code, "405") == 0) {
        return HTTP_METHOD_NOT_ALLOWED;
    } else if (strcmp(code, "414") == 0) {
        return HTTP_URI_TOO_LONG;
    } else if (strcmp(code, "431") == 0) {
        return HTTP_REQUEST_HEADER_FIELD_TOO_LARGE;
    } else if (strcmp(code, "500") == 0) {
        return HTTP_INTERNAL_SERVER_ERROR;
    } else if (strcmp(code, "505") == 0) {
        return HTTP_HTTP_VERSION_NOT_SUPPORTED;
    }

    return HTTP_CODE_UNKNOWN;
}

int parse_request_method(HttpRequestMethod method, char *buffer, size_t buffer_size) {
    if (buffer == NULL || buffer_size == 0) {
        puts("Cannot set request method for empty buffer.");
        return 1;
    }

    const char *request_method = NULL;

    switch (method) {
        case HTTP_GET:
            request_method = "GET";
            break;
        case HTTP_POST:
            request_method = "POST";
            break;
        case HTTP_PUT:
            request_method = "PUT";
            break;
        case HTTP_PATCH:
            request_method = "PATCH";
            break;
        case HTTP_DELETE:
            request_method = "DELETE";
            break;
        case HTTP_OPTIONS:
            request_method = "OPTIONS";
            break;
        case HTTP_METHOD_UNKNOWN:
        default:
            puts("Could not parse request method.");
            return 1;
    }

    return fill_string_buffer(buffer, buffer_size, request_method);
}

HttpRequestMethod get_request_method(const char *method) {
    if (method == NULL) {
        puts("Cannot get method from empty string.");
        return HTTP_METHOD_UNKNOWN;
    }

    if (strcmp(method, "GET") == 0) {
        return HTTP_GET;
    } else if (strcmp(method, "POST") == 0) {
        return HTTP_POST;
    } else if (strcmp(method, "PUT") == 0) {
        return HTTP_PUT;
    } else if (strcmp(method, "PATCH") == 0) {
        return HTTP_PATCH;
    } else if (strcmp(method, "DELETE") == 0) {
        return HTTP_DELETE;
    } else if (strcmp(method, "OPTIONS") == 0) {
        return HTTP_OPTIONS;
    }

    return HTTP_METHOD_UNKNOWN;
}

HttpRequest *parse_http_request(const unsigned char *byte_data, size_t data_size, HttpParseResult *parse_result) {
    if (byte_data == NULL || data_size == 0  || parse_result == NULL) {
        puts("Cannot parse HTTP request because one of the arguments is missing.");
        *parse_result = HTTP_PARSE_ERROR;
        return NULL;
    }

    HttpRequest *request = NULL;

    const char *first_space = strchr((const char *)byte_data, ' ');
    if (first_space == NULL) {
        puts("Could not find first space.");
        return NULL;
    }
    size_t method_size = (size_t)(first_space - (char *)byte_data);

    const char *second_space = strchr(first_space + 1, ' ');
    if (second_space == NULL) {
        puts("Could not find second space.");
        return NULL;
    }
    size_t target_size = (size_t)(second_space - first_space - 1);

    const char *first_linebr = strstr(second_space + 1, "\r\n");
    if (first_linebr == NULL) {
        puts("Could not find first line break.");
        return NULL;
    }
    size_t version_size = (size_t)(first_linebr - second_space - 1);

    char *first_line = duplicate_string((const char *)byte_data);
    if (first_line == NULL) {
        puts("Could not duplicate HTTP request data to get first line.");
        return NULL;
    }
    first_line[method_size + target_size + version_size + 2] = '\0';

    char method_string[method_size + 1], target[target_size + 1], version[version_size + 1];
    int scan_res = sscanf(first_line, "%s %s %s", method_string, target, version);

    if (scan_res < 3) {
        puts("Could not scan all fields in first line of HTTP request.");
        free(first_line);
        return NULL;
    }

    char *headers_start = strstr((const char *)byte_data, "\r\n");
    if (headers_start == NULL) {
        puts("Could not find start of HTTP requeest headers.");
        goto cleanup;
    }

    char *headers_end = strstr((const char *)byte_data, "\r\n\r\n");
    if (headers_end == NULL) {
        puts("Could not find end of HTTP requeest headers.");
        goto cleanup;
    }

    size_t headers_size = (size_t)(headers_end - headers_start - 2);

    char *headers_data = duplicate_string(headers_start + 2);
    if (headers_data == NULL) {
        puts("Could not duplicate HTTP request headers data.");
        goto cleanup;
    }
    headers_data[headers_size] = '\0';

    char *body_data = duplicate_string(headers_end + 4);
    if (body_data == NULL) {
        puts("Could not duplicate HTTP request body data.");
        goto cleanup;
    }
    size_t body_size = strlen(body_data);
    body_data[body_size] = '\0';
    
    //printf("Data size: %llu\n", data_size);
    //printf("Start line: %s %s %s\n", method_string, target, version);
    //printf("Body data:\n%s\n", body_data);
    //printf("Body size: %llu\n", body_size);
    //printf("Headers size: %llu\n", headers_size);

    HttpHeader *headers_arr = calloc(1, sizeof(*headers_arr));
    if (headers_arr == NULL) {
        puts("Could not allocate memory for headers array for HTTP request.");
        goto cleanup;
    }

    size_t idx = 0;

    //puts("Headers content:");

    for (char *headers_ptr = headers_start + 2;headers_ptr < headers_end;) {

        char *headers_endl = strstr(headers_ptr, "\r\n");
        if (headers_endl == NULL) {
            puts("Encountered error with headers pointer.");
            goto cleanup;
        }

        char *key_end = strchr(headers_ptr, ':');
        if (key_end == NULL) {
            puts("Could not find headers key.");
            goto cleanup;
        }

        // size_t line_size = (size_t)(headers_endl - headers_ptr);
        size_t key_size = (size_t)(key_end - headers_ptr);
        size_t value_size = (size_t)(headers_endl - key_end - 2);

        headers_arr[idx].key = duplicate_string(headers_ptr);
        if (headers_arr[idx].key == NULL) {
            puts("Failed to duplicate string for header key.");
            goto cleanup;
        }

        headers_arr[idx].value = duplicate_string(key_end + 2);
        if (headers_arr[idx].value == NULL) {
            puts("Failed to duplicate string for header value.");
            goto cleanup;
        }

        headers_arr[idx].key[key_size] = '\0';
        headers_arr[idx].value[value_size] = '\0';

        //printf("idx: %llu\nHeader key: %s\nHeader value: %s\n", idx, headers_arr[idx].key, headers_arr[idx].value);
        idx++;

        HttpHeader *temp_arr = realloc(headers_arr, (idx + 1) * sizeof(*headers_arr));
        if (temp_arr == NULL) {
            puts("Failed to reallocate memory for HttpHeader struct for HTTP request.");
            goto cleanup;
        }
        headers_arr = temp_arr;
        headers_ptr = headers_endl + 2;
    }

    //printf("Headers count: %llu\n", idx);

    HttpBody *request_body = http_body_init((const unsigned char *)body_data, body_size);
    if (request_body == NULL) {
        puts("Failed to initializee HttpBody struct for HTTP request.");
        goto cleanup;
    }

    HttpHeaders *request_headers = http_headers_init(headers_arr, idx);
    if (request_headers == NULL) {
        puts("Failed to initialize HttpHeaders struct for HTTP request.");
        goto cleanup;
    }

    request = http_request_init(method_string, target, version, request_headers, request_body);
    if (request == NULL) {
        puts("Failed to initialize HttpRequest struct for HTTP request.");
        goto cleanup;
    }

    

cleanup:
    free(headers_arr);
    free(body_data);
    free(headers_data);
    free(first_line);
    *parse_result = request == NULL ? HTTP_PARSE_ERROR : HTTP_PARSE_SUCCESS;
    return request;
}

HttpSerializeResult serialize_http_response(const HttpResponse *response, unsigned char *byte_buffer, size_t buffer_size) {
    if (response == NULL || response->headers == NULL || response->code_string == NULL || byte_buffer == NULL || buffer_size == 0) {
        puts("Cannot serailize HTTP response because one of the arguments is empty.");
        return HTTP_SERIALIZE_ERROR;
    }
    
    strcat((char *)byte_buffer, HTTP_VERSION);
    strcat((char *)byte_buffer, " ");
    strcat((char *)byte_buffer, response->code_string);
    strcat((char *)byte_buffer, "\r\n");

    for (size_t i = 0; i < response->headers->count; i++) {
        if (response->headers->headers[i].key == NULL || response->headers->headers[i].value == NULL) {
            puts("Cannot get HttpHeaders header key value pair for HTTP response serialization.");
            return HTTP_SERIALIZE_ERROR;
        }

        strcat((char *)byte_buffer, response->headers->headers[i].key);
        strcat((char *)byte_buffer, ": ");
        strcat((char *)byte_buffer, response->headers->headers[i].value);
        strcat((char *)byte_buffer, "\r\n");
    }
    strcat((char *)byte_buffer, "\r\n");

    if (response->body == NULL) {
        strcat((char *)byte_buffer, "");
    } else {
        strcat((char *)byte_buffer, (char *)response->body->data);
    }

    return HTTP_SERIALIZE_SUCCESS;
}

// Generic responses

HttpResponse *response_bad_request(void) {
    char *body_data = "400 Bad Request.";
    char body_size_str[64];
    snprintf(body_size_str, sizeof(body_size_str), "%llu", strlen(body_data));
    HttpBody *response_body = http_body_init((unsigned char *)body_data, strlen(body_data));

    HttpHeader header_arr[GENERIC_RESPONSE_HEADERS] = {{.key = "Content-Type", .value = "text/plain"}, {.key = "Content-Length", .value = body_size_str}};
    HttpHeaders *response_headers = http_headers_init(header_arr, 2);

    return http_response_init("400 Bad Request", response_headers, response_body);
}

HttpResponse *response_not_found(void) {
    char *body_data = "404 Not Found.";
    char body_size_str[64];
    snprintf(body_size_str, sizeof(body_size_str), "%llu", strlen(body_data));
    HttpBody *response_body = http_body_init((unsigned char *)body_data, strlen(body_data));

    HttpHeader header_arr[GENERIC_RESPONSE_HEADERS] = {{.key = "Content-Type", .value = "text/plain"}, {.key = "Content-Length", .value = body_size_str}};
    HttpHeaders *response_headers = http_headers_init(header_arr, 2);

    return http_response_init("404 Not Found", response_headers, response_body);
}

HttpResponse *response_uri_too_long(void) {
    char *body_data = "414 URI Too Long.";
    char body_size_str[64];
    snprintf(body_size_str, sizeof(body_size_str), "%llu", strlen(body_data));
    HttpBody *response_body = http_body_init((unsigned char *)body_data, strlen(body_data));

    HttpHeader header_arr[GENERIC_RESPONSE_HEADERS] = {{.key = "Content-Type", .value = "text/plain"}, {.key = "Content-Length", .value = body_size_str}};
    HttpHeaders *response_headers = http_headers_init(header_arr, 2);

    return http_response_init("414 URI Too Long", response_headers, response_body);
}

HttpResponse *response_internal_server_error(void) {
    char *body_data = "500 Internal Server Error.";
    char body_size_str[64];
    snprintf(body_size_str, sizeof(body_size_str), "%llu", strlen(body_data));
    HttpBody *response_body = http_body_init((unsigned char *)body_data, strlen(body_data));

    HttpHeader header_arr[GENERIC_RESPONSE_HEADERS] = {{.key = "Content-Type", .value = "text/plain"}, {.key = "Content-Length", .value = body_size_str}};
    HttpHeaders *response_headers = http_headers_init(header_arr, 2);

    return http_response_init("500 Internal Server Error", response_headers, response_body);
}