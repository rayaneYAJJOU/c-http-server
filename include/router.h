#ifndef ROUTER_H
#define ROUTER_H

#include "http.h"

typedef void *RouteHandler();

typedef struct {
    char *method;
    char *path;
} Route;

#endif