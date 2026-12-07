#ifndef SERVER_H
#define SERVER_H

#define PORT "8080"
#define BACKLOG 10

void WSA_init();

void ctrlc_handler_init();

void server_init();
void server_close();

static void server_socket_init();
static void server_socket_loop();

#endif