#ifndef SERVER_H
#define SERVER_H

#define PORT "8080"
#define BACKLOG 10
#define POLL_SIZE 51
#define POLL_TIMEOUT_MS 500

#define ERR_ADD_SOCKET_INVALID 1000
#define ERR_ADD_SOCKET_MAX 1001

int server_run(void);

#endif