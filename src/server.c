#include "server.h"
#include "http.h"
#include "router.h"

#include <stdio.h>
#include <stdlib.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

// Global server data
static struct addrinfo *server_info;
static SOCKET server_fd = INVALID_SOCKET; // Server socket file descriptor

static int fd_count = 0;
static LPWSAPOLLFD socket_fds = NULL;

// Handling program interrupt to break the main server loop and close the socket
// --------------------
static LONG stop_flag = FALSE;

static BOOL WINAPI CtrlHandler(DWORD fdwCtrlType) {
    if (fdwCtrlType == CTRL_C_EVENT || fdwCtrlType == CTRL_CLOSE_EVENT) {
        InterlockedExchange(&stop_flag, TRUE);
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

static int add_socket_fd(SOCKET client_fd) {
    if (client_fd == INVALID_SOCKET) {
        puts("Cannot add invalid socket");
        return ERR_ADD_SOCKET_INVALID;
    }

    if (fd_count >= POLL_SIZE) {
        fprintf(stderr, "Cannot add client socket %llu to a full poll list.\n", (unsigned long long)client_fd);

        return ERR_ADD_SOCKET_MAX;
    }

    socket_fds[fd_count].fd = client_fd;
    socket_fds[fd_count].events = POLLIN;
    socket_fds[fd_count].revents = 0;
    fd_count++;

    if (fd_count == POLL_SIZE) {
        socket_fds[0].events = 0; // Stop polling and prevent infinite loop
        puts("Reached poll size limit for socket file descriptors.");
    }

    return 0;
}

static void remove_socket_fd(int idx) {
    socket_fds[idx] = socket_fds[fd_count - 1];
    fd_count--;

    if (fd_count < POLL_SIZE) {
        socket_fds[0].events = POLLIN; // Restore polling
    }
}

static int read_data(SOCKET sender_fd, unsigned char *data_buffer, int buffer_size, int *WSA_error) {
    if (data_buffer == NULL || buffer_size == 0) {
        puts("Cannot read client data with empty buffer.");
        return READ_DATA_BUFFER_ERR;
    }

    while (TRUE) {
        int res_bytes = recv(sender_fd, (char *)data_buffer, buffer_size, 0);

        if (res_bytes > 0) {
            printf("Data received from client socket %llu:\n%.*s\n", (unsigned long long)sender_fd, res_bytes, (char *)data_buffer);
            continue;
        }

        if (res_bytes == 0) {
            // Peer performed an orderly shutdown.
            // Remove client and report disconnection.
            return READ_DATA_DC;
        }

        if (res_bytes == SOCKET_ERROR) {
            *WSA_error = WSAGetLastError();

            if (*WSA_error == WSAEWOULDBLOCK) {
                // All currently available data has been consumed.
                return READ_DATA_SUCCESS;
            }

            // Handle actual socket error.
            return READ_DATA_ERR;
        }
    }
}

static int send_data(SOCKET client_fd, const unsigned char *data_buffer, int buffer_size, int *bytes_sent, int *WSA_error) {
    if (data_buffer == NULL || buffer_size <= 0 || bytes_sent == NULL) {
        puts("Cannot send client data with empty buffer.");
        return SEND_DATA_BUFFER_ERR;
    }

    int total_sent = *bytes_sent;

    while (total_sent < buffer_size) {
        int res_bytes = send(client_fd, (const char *)(data_buffer + total_sent), buffer_size - total_sent, 0);

        if (res_bytes > 0) {
            //printf("Sent %d bytes to client socket %llu\n", res_bytes, (unsigned long long)client_fd);
            total_sent += res_bytes;
            continue;
        }

        if (res_bytes == SOCKET_ERROR) {
            *WSA_error = WSAGetLastError();

            if (*WSA_error == WSAEWOULDBLOCK) {
                // OS send buffer is full; save progress and wait for POLLOUT.
                *bytes_sent = total_sent;
                return SEND_DATA_WOULDBLOCK;
            }

            *bytes_sent = total_sent;
            return SEND_DATA_ERR;
        }
    }

    *bytes_sent = total_sent;
    printf("Data sent to client socket %llu:\n%s\n", (unsigned long long)client_fd, (char *)data_buffer);
    return SEND_DATA_SUCCESS;
}

static int handle_client_connection(void) {
    struct sockaddr_in client_addr;
    int client_addrlen = sizeof(client_addr);

    SOCKET client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_addrlen);

    if (client_fd == INVALID_SOCKET) {
        int WSA_error = WSAGetLastError();

        if (WSA_error == WSAEWOULDBLOCK) {
            return 0;
        }

        fprintf(stderr, "Could not accept client socket: %d", WSA_error);
        return WSA_error;
    }

    char ipv4_buffer[INET_ADDRSTRLEN];
    PCSTR ntop_result = inet_ntop(AF_INET, &client_addr.sin_addr, ipv4_buffer, sizeof(ipv4_buffer));

    if (ntop_result == NULL) {
        int WSA_error = WSAGetLastError();
        fprintf(stderr, "Could not retrieve client IPv4 address: %d for client socket %llu\n", WSA_error, (unsigned long long)client_fd);
        ntop_result = "";
    }

    u_long mode = 1;
    int nblock_status = ioctlsocket(client_fd, FIONBIO, &mode);

    if (nblock_status == SOCKET_ERROR) {
        int WSA_error = WSAGetLastError();
        closesocket(client_fd);
        fprintf(stderr, "Could not make client socket %llu non-blocking.\n", (unsigned long long)client_fd);
        return WSA_error;
    }

    int status = add_socket_fd(client_fd);

    if (status != 0) {
        closesocket(client_fd);
        fprintf(stderr, "Failed to add client socket %llu to the pool.\n", (unsigned long long)client_fd);
        return status;
    }

    printf("Accepted new connection from %s on client socket %llu!\n", ntop_result, (unsigned long long)client_fd);
    return 0;
}

static int handle_client_data(int idx) {
    int WSA_read_error, WSA_send_error;
    unsigned char read_data_buffer[CLIENT_DATA_BUFFER], send_data_buffer[CLIENT_DATA_BUFFER];
    memset(read_data_buffer, 0, sizeof(read_data_buffer));
    memset(send_data_buffer, 0, sizeof(send_data_buffer));

    int result = 0;

    SOCKET sender_fd = socket_fds[idx].fd;

    if (sender_fd == INVALID_SOCKET) {
        fprintf(stderr, "Could not handle client data at index %d.\n", idx);
        result = 1;
        goto cleanup;
    }

    int read_status = read_data(sender_fd, read_data_buffer, sizeof(read_data_buffer), &WSA_read_error);

    switch (read_status) {
        case READ_DATA_DC:
            printf("Client socket %llu disconnected.\n", (unsigned long long)sender_fd);

            closesocket(sender_fd);
            remove_socket_fd(idx);
            break;
        case READ_DATA_ERR:
            fprintf(stderr, "Client data handling failed: %d\n", WSA_read_error);

            closesocket(sender_fd);
            remove_socket_fd(idx);
            break;
    }

    if (read_status != 0) {
        result = 1;
        goto cleanup;
    }

    HttpParseResult parse_result = HTTP_PARSE_INCOMPLETE;
    HttpRequest *request = parse_http_request(read_data_buffer, strlen((const char *)read_data_buffer), &parse_result);

    if (parse_result == HTTP_PARSE_INCOMPLETE || parse_result == HTTP_PARSE_ERROR) {
        puts("Failed to parse HTTP request from client data.");
        result = 1;
        goto cleanup;
    }

    HttpResponse *response = router_dispatch(request);
    HttpSerializeResult response_result = serialize_http_response(response, send_data_buffer, sizeof(send_data_buffer));

    if (response_result == HTTP_SERIALIZE_ERROR) {
        result = 1;
        goto cleanup;
    }

    int sent = 0;
    int send_status = send_data(sender_fd, send_data_buffer, sizeof(send_data_buffer), &sent, &WSA_send_error);

    switch (send_status) {
        case SEND_DATA_DC:
            printf("Client socket %llu disconnected.\n", (unsigned long long)sender_fd);

            closesocket(sender_fd);
            remove_socket_fd(idx);
            break;
        case SEND_DATA_ERR:
            fprintf(stderr, "Client data handling failed: %d\n", WSA_read_error);

            closesocket(sender_fd);
            remove_socket_fd(idx);
            break;
    }

    if (send_status != 0) {
        result = 1;
        goto cleanup;
    }

cleanup:
    free_http_request(request);
    free_http_response(response);
    return result;
}

// Cleanup functions for allocated data

static void free_server_info(void) {
    if (server_info != NULL) {
        freeaddrinfo(server_info);
        server_info = NULL;
    }
}

static void free_socket_fds(void) {
    if (socket_fds == NULL) {
        return;
    }

    for (int i = 0; i < fd_count; i++) {
        SOCKET socket_fd = socket_fds[i].fd;
        if (socket_fd != server_fd) {
            closesocket(socket_fd);
        }
    }

    free(socket_fds);
    socket_fds = NULL;
    fd_count = 0;
}

static void close_server_socket(void) {
    if (server_fd != INVALID_SOCKET) {
        closesocket(server_fd);
        server_fd = INVALID_SOCKET;
    }
}

// Main socket() -> bind() -> listen() setup
static int server_socket_init(void) {
    server_fd = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    if (server_fd == INVALID_SOCKET) {
        int WSA_error = WSAGetLastError();
        fprintf(stderr, "Server socket failed to initialize: %d", WSA_error);
        return WSA_error;
    }

    printf("Server socket initialized successfully: %llu\n", (unsigned long long)server_fd);

    int bind_status = bind(server_fd, server_info->ai_addr, server_info->ai_addrlen);

    if (bind_status != 0) {
        int WSA_error = WSAGetLastError();
        fprintf(stderr, "Server socket failed to bind: %d\n", WSA_error);
        return WSA_error;
    }

    puts("Server socket binded successfully.");

    u_long mode = 1;
    int nblock_status = ioctlsocket(server_fd, FIONBIO, &mode);

    if (nblock_status == SOCKET_ERROR) {
        int WSA_error = WSAGetLastError();
        fprintf(stderr, "Could not make listening socket non-blocking: %d\n", WSA_error);
        return WSA_error;
    }

    int listen_status = listen(server_fd, BACKLOG);

    if (listen_status != 0) {
        int WSA_error = WSAGetLastError();
        fprintf(stderr, "Server socket failed to set listen endpoint: %d", WSA_error);
        return WSA_error;
    }

    puts("Server socket listen endpoint set successfully.");
    return 0;
}

// Main server socket loop
static int server_socket_loop(void) {
    printf("Server listening on port %s. Press Ctrl+C to stop...\n", PORT);

    while (!InterlockedCompareExchange(&stop_flag, FALSE, FALSE)) {
        int poll_status = WSAPoll(socket_fds, fd_count, POLL_TIMEOUT_MS);

        if (poll_status == SOCKET_ERROR) {
            int WSA_error = WSAGetLastError();
            fprintf(stderr, "Poll encountered an error: %d", WSA_error);
            return WSA_error;
        }

        for (int i = 0; i < fd_count;) {
            SOCKET socket_fd = socket_fds[i].fd;
            short events = socket_fds[i].revents;

            if (events & POLLNVAL) {
                // Remove invalid socket.
                if (socket_fd == server_fd) {
                    return 1;
                }
                remove_socket_fd(i);
                closesocket(socket_fd);
                continue;
            }

            if (events & POLLERR) {
                // Handle socket error.
                if (socket_fd == server_fd) {
                    return 1;
                }

                int socket_error = 0;
                int opt_len = sizeof(socket_error);

                int status = getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, (char *)&socket_error, &opt_len);

                if (status == SOCKET_ERROR) {
                    int WSA_error = WSAGetLastError();
                    fprintf(stderr, "getsockopt failed: %d\n", WSA_error);
                } else {
                    fprintf(stderr, "Client socket %llu encountered an error: %d\n", (unsigned long long)socket_fd, socket_error);
                }

                remove_socket_fd(i);
                closesocket(socket_fd);
                continue;
            }

            if (events & POLLIN) {
                if (socket_fd == server_fd) {
                    int status = handle_client_connection();

                    if (status != 0) {
                        i++;
                        continue;
                    }
                } else {
                   int status = handle_client_data(i);

                   if (status != 0) {
                        continue;
                   }
                }
            }

            if (events & POLLHUP) {
                // Close and remove disconnected client.
                if (socket_fd == server_fd) {
                    fprintf(stderr, "Listening socket encountered a hangup.\n");
                    return 1;
                }

                printf("Client socket %llu disconnected.\n", (unsigned long long)socket_fd);

                remove_socket_fd(i);
                closesocket(socket_fd);
                continue;
            }

            i++;
        }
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

    socket_fds = malloc(sizeof(*socket_fds) * POLL_SIZE);

    if (socket_fds == NULL) {
        fprintf(stderr, "Failed to allocate socket poll array.\n");
        goto cleanup;
    }

    socket_fds[0].fd = server_fd;
    socket_fds[0].events = POLLIN;
    socket_fds[0].revents = 0;
    fd_count = 1;

    status = router_init();

    if (status != 0) {
        fprintf(stderr, "Failed to initiate router.\n");
        goto cleanup;
    }

    status = server_socket_loop();

    if (status != 0) {
        fprintf(stderr, "Socket loop failed: %d\n", status);
        goto cleanup;
    }

    result = EXIT_SUCCESS;

cleanup:
    SetConsoleCtrlHandler(CtrlHandler, FALSE);
    free_server_info();
    free_socket_fds();
    close_server_socket();

    if (wsa_started) {
        WSACleanup();
    }

    puts("Server closed.");
    
    return result;
}