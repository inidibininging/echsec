#ifndef UDP_SERVER__H
#define UDP_SERVER__H

#include <stdint.h>
#include "../src/types.h"

typedef struct {
    uint16_t port;
    char function_name[64];
} server_args_t;

typedef struct {
    int socket_fd;
    uint16_t port;
    char* target_function;
} udp_server_t;

// Starts a UDP server in a separate thread.
// callback is the function that will be called when a packet is received.
void* start_udp_server(void* arg);

// Helper to stop the server (optional, but good for completeness)
void stop_udp_server(udp_server_t* server);

#endif
