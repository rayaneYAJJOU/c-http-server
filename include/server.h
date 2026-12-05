#ifndef SERVER_H
#define SERVER_H

#define PORT "8080"
#define BACKLOG 10

void WSA_init();

void server_init();
void server_run();
void server_shutdown();

void server_socket_init();

#endif