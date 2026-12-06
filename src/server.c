#include "server.h"

#include <stdio.h>
#include <stdlib.h>
#include <winsock2.h>
#include <ws2tcpip.h>

int status;
struct addrinfo hints;
struct addrinfo *server_info;

int socket_fd;

void WSA_init() {
    WSADATA wsa_data;

    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        fprintf(stderr, "WSAStartup failed.\n");
        exit(1);
    }

    printf("WSA initialized successfuly.\n");
}

void server_init() {
    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    status = getaddrinfo(NULL, PORT, &hints, &server_info);

    if (status != 0) {
        fprintf(stderr, "gai error: %s\n", gai_strerror(status));
        exit(1);
    }

    printf("Server initialized successfuly.\n");
}

void server_shutdown() {
    if (server_info != NULL) {
        freeaddrinfo(server_info);
    }
}

void server_socket_init() {
    socket_fd = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    if (socket_fd < 0) {
        fprintf(stderr, "Server socket failed to initialize");
        exit(1);
    }

    printf("Server socket initialized successfully: %d\n", socket_fd);

    int bind_status = bind(socket_fd, server_info->ai_addr, server_info->ai_addrlen);

    if (bind_status != 0) {
        fprintf(stderr, "Server socket failed to bind");
        exit(1);
    }

    printf("Server socket binded successfully.\n");

    int listen_status = listen(socket_fd, BACKLOG);

    if (listen_status != 0) {
        fprintf(stderr, "Server socket failed to set listen endpoint");
        exit(1);
    }

    printf("Server socket listen endpoint set successfully.\n");
}