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

static int ctrlc_handler_init() {
    return SetConsoleCtrlHandler(CtrlHandler, TRUE);
}
// --------------------

// Initialize WinSocket2
static int WSA_init() {
    WSADATA wsa_data;

    return WSAStartup(MAKEWORD(2, 2), &wsa_data);
}

static void free_server_info() {
    if (server_info != NULL) {
        freeaddrinfo(server_info);
        server_info = NULL;
    }
}

static void close_server_socket() {
    if (socket_fd != INVALID_SOCKET) {
        closesocket(socket_fd);
        socket_fd = INVALID_SOCKET;
    }
}

// Main socket() -> bind() -> listen() setup
static int server_socket_init() {
    socket_fd = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    if (socket_fd == INVALID_SOCKET) {
        fprintf(stderr, "Server socket failed to initialize: %d", WSAGetLastError());
        return WSAGetLastError();
    }

    printf("Server socket initialized successfully: %llu\n", socket_fd);

    int bind_status = bind(socket_fd, server_info->ai_addr, server_info->ai_addrlen);

    if (bind_status != 0) {
        fprintf(stderr, "Server socket failed to bind: %d", WSAGetLastError());
        return WSAGetLastError();
    }

    printf("Server socket binded successfully.\n");

    int listen_status = listen(socket_fd, BACKLOG);

    if (listen_status != 0) {
        fprintf(stderr, "Server socket failed to set listen endpoint: %d", WSAGetLastError());
        return WSAGetLastError();
    }

    printf("Server socket listen endpoint set successfully.\n");
    return 0;
}

// Main server socket loop
static int server_socket_loop() {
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

    return 0;
}

// Handle server cleanup
void server_close() {
    free_server_info();
    close_server_socket();
    WSACleanup();
    
    printf("Server closed.\n");
}

// Initialize address information and run server
int server_run(void) {
    int result = EXIT_FAILURE;
    BOOL wsa_started = FALSE;

    struct addrinfo hints = {0};

    int status = WSA_init();

    if (status != 0) {
        fprintf(stderr, "WSAStartup failed: %d\n", status);
        return status;
    }

    wsa_started = TRUE;

    if (!ctrlc_handler_init()) {
        fprintf(stderr, "Failed to set console control handler.\n");
        goto cleanup;
    }

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    status = getaddrinfo(NULL, PORT, &hints, &server_info);

    if (status != 0) {
        fprintf(stderr, "getaddrinfo failed: %s\n", gai_strerror(status));
        goto cleanup;
    }

    status = server_socket_init();

    if (status != 0) {
        fprintf(stderr, "Socket initialization failed: %d\n", status);
        goto cleanup;
    }

    status = server_socket_loop();

    if (status != 0) {
        fprintf(stderr, "Socket loop failed: %d\n", status);
        goto cleanup;
    }

    result = EXIT_SUCCESS;

cleanup:
    free_server_info();
    close_server_socket();

    if (wsa_started) {
        WSACleanup();
    }

    return result;
}