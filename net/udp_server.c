#include "udp_server.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>

// This will be implemented in src/machine.c
extern void vm_execute_udp_callback(const char* function_name, const char* client_id, const char* message);

void* start_udp_server(void* arg) {
    server_args_t* args = (server_args_t*)arg;
    int s;
    struct sockaddr_in si_me, si_other;
    socklen_t slen = sizeof(si_other);
    char buf[512];

    if ((s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1) {
        perror("socket");
        return NULL;
    }

    memset((char *) &si_me, 0, sizeof(si_me));
    si_me.sin_family = AF_INET;
    si_me.sin_port = htons(args->port);
    si_me.sin_addr.s_addr = htonl(INADDR_ANY);

    if( bind(s , (struct sockaddr*)&si_me, sizeof(si_me) ) == -1) {
        perror("bind");
        close(s);
        return NULL;
    }

    while(1) {
        int recv_len = recvfrom(s, buf, 512 - 1, 0, (struct sockaddr *) &si_other, &slen);
        if (recv_len == -1) {
            perror("recvfrom");
            continue;
        }
        buf[recv_len] = '\0';

        char client_id[64];
        snprintf(client_id, sizeof(client_id), "%s:%d", inet_ntoa(si_other.sin_addr), ntohs(si_other.sin_port));

        // Call back into the VM to execute the script function
        vm_execute_udp_callback(args->function_name, client_id, buf);
    }

    close(s);
    free(args);
    return NULL;
}
