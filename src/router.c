#include "router.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

Route routes[MAX_ROUTES];
size_t routes_count = 0;

int router_init(void) {

    if (router_add("GET", "/index.html", "", get_index_html) != 0) {
        perror("Could not add route to /index.html");
        return 1;
    }

    if (router_add("GET", "/index", "", get_index_html) != 0) {
        perror("Could not add route to /index");
        return 1;
    }

    if (router_add("GET", "/ping", "", get_ping) != 0) {
        perror("Could not add route to /ping");
        return 1;
    }

    puts("Server router initialized.");
    return 0;
}

int router_add(const char *method, const char *path, const char *query, RouteHandler handler) {
    if (routes_count >= MAX_ROUTES) {
        puts("Reached max route capacity.");
        return 1;
    }

    if (method == NULL || path == NULL || handler == NULL) {
        puts("Could not add route because one of the arguments is NULL.");
        return 1;
    }

    memset(routes[routes_count].method, 0, sizeof(routes[routes_count].method));
    memset(routes[routes_count].path, 0, sizeof(routes[routes_count].path));
    memset(routes[routes_count].query, 0, sizeof(routes[routes_count].query));

    fill_string_buffer(routes[routes_count].method, sizeof(routes[routes_count].method), method);
    fill_string_buffer(routes[routes_count].path, sizeof(routes[routes_count].path), path);

    if (query == NULL) {
        routes[routes_count].query[0] = '\0';
    } else {
        fill_string_buffer(routes[routes_count].query, sizeof(routes[routes_count].query), query);
    }
    
    routes[routes_count].handler = handler;
    routes_count++;

    return 0;
}

HttpResponse *router_dispatch(const HttpRequest *request) {
    char request_path_buffer[MAX_PATH];
    char request_query_buffer[MAX_QUERY];
    request_query_buffer[0] = '\0';

    char *question_mark = strchr(request->target, '?');
    if (question_mark != NULL) {
        size_t path_len = (size_t)(question_mark - request->target);
        if (path_len >= sizeof(request_path_buffer)) {
            return response_uri_too_long();
        }
        memcpy(request_path_buffer, request->target, path_len);
        request_path_buffer[path_len] = '\0';

        int status = fill_string_buffer(request_query_buffer, sizeof(request_query_buffer), question_mark + 1);
        if (status != 0) {
            return status == FILL_STRING_BUFFER_OVERFLOW ? response_uri_too_long() : response_bad_request();
        }
    } else {
        int status = fill_string_buffer(request_path_buffer, sizeof(request_path_buffer), request->target);
        if (status != 0) {
            return status == FILL_STRING_BUFFER_OVERFLOW ? response_uri_too_long() : response_bad_request();
        }
    }

    size_t len = strlen(request_path_buffer);
    if (len > 1 && request_path_buffer[len - 1] == '/') {
        request_path_buffer[len - 1] = '\0';
    }

    for (size_t i = 0; i < routes_count; i++) {
        if (strcmp(routes[i].method, request->method_string) != 0 || strcmp(routes[i].path, request_path_buffer) != 0) {
            continue;
        }

        if (routes[i].query[0] == '\0') {
            return routes[i].handler(request);
        }

        if (strcmp(routes[i].query, request_query_buffer) == 0) {
            return routes[i].handler(request);
        }
    }

    return response_not_found();
}

// Route handlers

HttpResponse *get_index_html(const HttpRequest *request) {
    size_t file_len = 0;
    char *file_content = read_file_bytes("public/index.html", &file_len);

    if (file_content == NULL) {
        perror("Could not get file.html content");
        return response_internal_server_error();
    }

    char body_size_str[64];
    snprintf(body_size_str, sizeof(body_size_str), "%llu", strlen(file_content));
    HttpBody *response_body = http_body_init((unsigned char *)file_content, strlen(file_content));

    HttpHeader header_arr[2] = {{.key = "Content-Type", .value = "text/html; charset=utf-8"}, {.key = "Content-Length", .value = body_size_str}};
    HttpHeaders *response_headers = http_headers_init(header_arr, 2);

    return http_response_init("200 OK", response_headers, response_body);
}

HttpResponse *get_index(const HttpRequest *request) {
    char *body_data = "";
    HttpBody *response_body = http_body_init((unsigned char *)"", strlen(body_data));

    HttpHeader header_arr[3] = {{.key = "Location", .value = "/index.html; charset=utf-8"}, {.key = "Content-Length", .value = "0"}, {.key = "Connection", .value = "keep-alive"}};
    HttpHeaders *response_headers = http_headers_init(header_arr, 3);

    return http_response_init("302 Found", response_headers, response_body);
}

HttpResponse *get_ping(const HttpRequest *request) {
    char *body_data = "Pong!";
    char body_size_str[64];
    snprintf(body_size_str, sizeof(body_size_str), "%llu", strlen(body_data));
    HttpBody *response_body = http_body_init((unsigned char *)body_data, strlen(body_data));

    HttpHeader header_arr[2] = {{.key = "Content-Type", .value = "text/plain"}, {.key = "Content-Length", .value = body_size_str}};
    HttpHeaders *response_headers = http_headers_init(header_arr, 2);

    return http_response_init("200 OK", response_headers, response_body);
}