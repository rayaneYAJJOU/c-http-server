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

static int ctrlc_handler_init(void) {
    return SetConsoleCtrlHandler(CtrlHandler, TRUE);
}
// --------------------

// Initialize WinSocket2
static int WSA_init(void) {
    WSADATA wsa_data;

    return WSAStartup(MAKEWORD(2, 2), &wsa_data);
}

static void free_server_info(void) {
    if (server_info != NULL) {
        freeaddrinfo(server_info);
        server_info = NULL;
    }
}

static void close_server_socket(void) {
    if (socket_fd != INVALID_SOCKET) {
        closesocket(socket_fd);
        socket_fd = INVALID_SOCKET;
    }
}

// Main socket() -> bind() -> listen() setup
static int server_socket_init(void) {
    socket_fd = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    if (socket_fd == INVALID_SOCKET) {
        int WSA_error = WSAGetLastError();
        fprintf(stderr, "Server socket failed to initialize: %d", WSA_error);
        return WSA_error;
    }

    printf("Server socket initialized successfully: %llu\n", (unsigned long long)socket_fd);

    int bind_status = bind(socket_fd, server_info->ai_addr, server_info->ai_addrlen);

    if (bind_status != 0) {
        int WSA_error = WSAGetLastError();
        fprintf(stderr, "Server socket failed to bind: %d", WSA_error);
        return WSA_error;
    }

    printf("Server socket binded successfully.\n");

    int listen_status = listen(socket_fd, BACKLOG);

    if (listen_status != 0) {
        int WSA_error = WSAGetLastError();
        fprintf(stderr, "Server socket failed to set listen endpoint: %d", WSA_error);
        return WSA_error;
    }

    printf("Server socket listen endpoint set successfully.\n");
    return 0;
}

// Main server socket loop
static int server_socket_loop(void) {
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

// Initialize server and run it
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

    free_server_info();

    status = server_socket_loop();

    if (status != 0) {
        fprintf(stderr, "Socket loop failed: %d\n", status);
        goto cleanup;
    }

    result = EXIT_SUCCESS;

cleanup:
    close_server_socket();

    if (wsa_started) {
        WSACleanup();
    }

    printf("Server closed.\n");
    
    return result;
}