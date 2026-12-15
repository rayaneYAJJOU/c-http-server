#include "router.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

Route routes[MAX_ROUTES];
size_t routes_count = 0;

int router_init(void) {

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
    fill_string_buffer(routes[routes_count].query, sizeof(routes[routes_count].query), query);
    routes[routes_count].handler = handler;
    routes_count++;

    return 0;
}

// Route handlers

HttpResponse *router_dispatch(const HttpRequest *request) {
    for (size_t i = 0; i < routes_count; i++) {
        char request_path_buffer[MAX_PATH];

        int status = fill_string_buffer(request_path_buffer, sizeof(request_path_buffer), request->target);
        if (status != 0) {
            puts("Could not get fill request path buffer from request target.");
            return response_internal_server_error();
        }

        char *question_mark = strchr(request_path_buffer, '?');
        if (question_mark != NULL) {
            question_mark[0] = '\0';
        }

        if (strcmp(routes[i].method, request->method_string) == 0 && strcmp(routes[i].path, request_path_buffer) == 0) {
            return routes[i].handler(request);
        }
    }

    return response_not_found();
}