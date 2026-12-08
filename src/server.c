#include "server.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

// Global server data
struct addrinfo *server_info;
SOCKET socket_fd = INVALID_SOCKET; // Server socket file descriptor

// Handling program interrupt to break the main server loop and close the socket
// --------------------
volatile BOOL stop_flag = FALSE;

BOOL WINAPI CtrlHandler(DWORD fdwCtrlType) {
    if (fdwCtrlType == CTRL_C_EVENT || fdwCtrlType == CTRL_CLOSE_EVENT) {
        stop_flag = TRUE;
        return TRUE;
    }
    return FALSE;
}

static void ctrlc_handler_init() {
    BOOL handler_status = SetConsoleCtrlHandler(CtrlHandler, TRUE);

    if (!handler_status) {
        printf("Failed to set console control handler.\n");
        exit(1);
    }
}
// --------------------

// Initialize WinSocket2
static void WSA_init() {
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);

    if (result != 0) {
        fprintf(stderr, "WSAStartup failed: %d\n", result);
        exit(1);
    }

    printf("WSA initialized successfuly.\n");
}

// Main socket() -> bind() -> listen() setup
static void server_socket_init() {
    socket_fd = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    if (socket_fd == INVALID_SOCKET) {
        fprintf(stderr, "Server socket failed to initialize: %d", WSAGetLastError());
        server_close();
        exit(1);
    }

    printf("Server socket initialized successfully: %llu\n", socket_fd);

    int bind_status = bind(socket_fd, server_info->ai_addr, server_info->ai_addrlen);

    if (bind_status != 0) {
        fprintf(stderr, "Server socket failed to bind: %d", WSAGetLastError());
        server_close();
        exit(1);
    }

    printf("Server socket binded successfully.\n");

    int listen_status = listen(socket_fd, BACKLOG);

    if (listen_status != 0) {
        fprintf(stderr, "Server socket failed to set listen endpoint: %d", WSAGetLastError());
        server_close();
        exit(1);
    }

    freeaddrinfo(server_info);
    server_info = NULL;

    printf("Server socket listen endpoint set successfully.\n");
}

// Main server socket loop
static void server_socket_loop() {
    printf("Server listening on port %s. Press Ctrl+C to stop...\n", PORT);

    while (!stop_flag) {
        SOCKET client_socket = accept(socket_fd, NULL, NULL);

        if (client_socket == INVALID_SOCKET) {
            if (stop_flag) {
                break;
            }
            printf("accept() error: %d\n", WSAGetLastError());
            continue;
        }

        printf("Client connected!\n");
        closesocket(client_socket);
    }
}

// Initialize address information and run server
void server_run() {
    int status;
    struct addrinfo hints;

    WSA_init();
    ctrlc_handler_init();

    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    status = getaddrinfo(NULL, PORT, &hints, &server_info);

    if (status != 0) {
        fprintf(stderr, "gai error: %s\n", gai_strerror(status));
        WSACleanup();
        exit(1);
    }

    printf("Server initialized successfuly.\n");

    server_socket_init();
    server_socket_loop();
}

void server_close() {
    if (socket_fd != INVALID_SOCKET) {
        closesocket(socket_fd);
        socket_fd = INVALID_SOCKET;
    }
    WSACleanup();
    printf("Server closed.\n");
}