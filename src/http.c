#include "http.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

struct HttpBody {
    unsigned char *data;
    size_t size;
    size_t capacity;
};

struct HttpHeaders {
    HttpHeader *headers;
    size_t count;
    size_t capacity;
};

struct HttpRequest {
    HttpRequestMethod method;
    char *method_string;
    char *target;
    char *version;
    
    HttpHeaders *headers;
    HttpBody *body;
};

struct HttpResponse {
    HttpStatusCode code;
    char *code_string;

    HttpHeaders *headers;
    HttpBody *body;
};

static int fill_string_buffer(char *buffer, int buffer_size, const char *text) {
    if (buffer == NULL || text == NULL || buffer_size <= 0) {
        puts("Cannot fill empty buffer or fill with empty text.");
        return 1;
    }

    int res_bytes = snprintf(buffer, buffer_size, "%s", text);

    if (res_bytes < 0 || res_bytes >= buffer_size) {
        puts("Failed to fill buffer.");
        return 1;
    }

    return 0;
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

    HttpBody *body = malloc(sizeof(*body));
    if (body == NULL) {
        puts("Failed to allocate memory for HttpBody struct.");
        return NULL;
    }

    memset(body, 0, sizeof(*body));

    size_t initial_cap = data_size > BODY_INITIAL_CAPACITY ? data_size : BODY_INITIAL_CAPACITY;
    body->capacity = initial_cap;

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

    return body;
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

    HttpHeaders *headers = malloc(sizeof(*headers));
    if (headers == NULL) {
        puts("Failed to allocate memory for HttpHeaders struct.");
        return NULL;
    }

    memset(headers, 0, sizeof(*headers));

    size_t initial_cap = headers_count > HEADERS_INITIAL_CAPACITY ? headers_count : HEADERS_INITIAL_CAPACITY;
    headers->capacity = initial_cap;

    headers->headers = malloc(initial_cap * sizeof(*headers->headers));
    if (headers->headers == NULL) {
        puts("Failed to allocate memory for HttpHeaders headers.");
        free_http_headers(headers);
        return NULL;
    }

    for (size_t i = 0; i < headers_count; i++) {
        headers->headers[i].key = NULL;
        headers->headers[i].value = NULL;
        headers->count++;

        if (header_arr[i].key == NULL) {
            puts("Cannot get key from header array for HttpHeaders struct");
            free_http_headers(headers);
            return NULL;
        }
        headers->headers[i].key = malloc(strlen(header_arr[i].key) + 1);
        if (headers->headers[i].key == NULL) {
            puts("Failed to allocate memory for header key for HttpHeaders struct.");
            free_http_headers(headers);
            return NULL;
        }
        strcpy(headers->headers[i].key, header_arr[i].key);
        
        if (header_arr[i].value == NULL) {
            puts("Cannot get value from header array for HttpHeaders struct");
            free_http_headers(headers);
            return NULL;
        }
        headers->headers[i].value = malloc(strlen(header_arr[i].value) + 1);
        if (headers->headers[i].value == NULL) {
            puts("Failed to allocate memory for header value for HttpHeaders struct.");
            free_http_headers(headers);
            return NULL;
        }
        strcpy(headers->headers[i].value, header_arr[i].value);
    }

    return headers;
}

HttpRequest *http_request_init(const char *method_string, const char *target, const char *version, HttpHeaders *headers, HttpBody *body) {
    if (method_string == NULL || target == NULL || version == NULL || headers == NULL || body == NULL) {
        puts("Cannot initialize HttpRequest struct because one of the arguments is empty.");
        return NULL;
    }

    HttpRequest *request = malloc(sizeof(*request));

    if (request == NULL) {
        puts("Failed to allocate memory for HttpRequest struct");
        return NULL;
    }

    memset(request, 0, sizeof(*request));

    request->method_string = malloc(strlen(method_string) + 1);
    if (request->method_string == NULL) {
        puts("Failed to allocate memory for HttpRequest struct method.");
        free_http_request(request);
        return NULL;
    }
    strcpy(request->method_string, method_string);
    request->method = get_request_method(method_string);

    request->target = malloc(strlen(target) + 1);
    if (request->target == NULL) {
        puts("Failed to allocate memory for HttpRequest struct target.");
        free_http_request(request);
        return NULL;
    }
    strcpy(request->target, target);

    request->version = malloc(strlen(version) + 1);
    if (request->version == NULL) {
        puts("Failed to allocate memory for HttpRequest struct version.");
        free_http_request(request);
        return NULL;
    }
    strcpy(request->version, version);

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

    HttpResponse *response = malloc(sizeof(*response));

    if (response == NULL) {
        puts("Failed to allocate memory for HttpResponse struct");
        return NULL;
    }

    memset(response, 0, sizeof(*response));

    response->code_string = malloc(strlen(code_string) + 1);
    if (response->code_string == NULL) {
        puts("Failed to allocate memory for HttpResponse struct code.");
        free_http_response(response);
        return NULL;
    }
    strcpy(response->code_string, code_string);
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

 void free_http_body(HttpBody *body) {
    if (body == NULL) {
        return;
    }

    free(body->data);
    free(body);
}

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

int parse_status_code(HttpStatusCode code, char *buffer, int buffer_size) {
    if (buffer == NULL || buffer_size <= 0) {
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
    } else if (strcmp(code, "500") == 0) {
        return HTTP_INTERNAL_SERVER_ERROR;
    } else if (strcmp(code, "505") == 0) {
        return HTTP_HTTP_VERSION_NOT_SUPPORTED;
    }

    return HTTP_CODE_UNKNOWN;
}

int parse_request_method(HttpRequestMethod method, char *buffer, int buffer_size) {
    if (buffer == NULL || buffer_size <= 0) {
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