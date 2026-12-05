#include "server.h"

int main() {
    WSA_init();
    server_init();

    server_socket_init();

    server_shutdown();

    return 0;
}