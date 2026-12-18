#ifndef ROUTER_H
#define ROUTER_H

#include "http.h"

#include <stddef.h>

#define MAX_ROUTES 256
#define MAX_QUERY 1024
#define MAX_PATH 256
#define MAX_METHOD 16

#define MAX_BODY 8192

typedef HttpResponse *(*RouteHandler)(const HttpRequest *request);

typedef struct Route {
    char query[MAX_QUERY];
    char path[MAX_PATH];
    char method[MAX_PATH];
    RouteHandler handler;
} Route;

int router_init(void);
int router_add(const char *method, const char *path, const char *query, RouteHandler handler);
HttpResponse *router_dispatch(const HttpRequest *request);

HttpResponse *get_index_html(const HttpRequest *request);
HttpResponse *get_index(const HttpRequest *request);
HttpResponse *get_ping(const HttpRequest *request);
HttpResponse *post_submit(const HttpRequest *request);
HttpResponse *get_(const HttpRequest *request);

HttpResponse *response_bad_request(const HttpRequest *request);
HttpResponse *response_forbidden(const HttpRequest *request);
HttpResponse *response_not_found(const HttpRequest *request);
HttpResponse *response_uri_too_long(const HttpRequest *request);
HttpResponse *response_internal_server_error(const HttpRequest *request);

#endif