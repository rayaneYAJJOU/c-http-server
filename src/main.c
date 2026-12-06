#include "server.h"

int main() {
    WSA_init();
    ctrlc_handler_init();

    server_init();

    server_socket_init();
    server_socket_loop();

    server_close();

    return 0;
}