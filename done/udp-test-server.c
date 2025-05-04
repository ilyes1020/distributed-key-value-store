#include "socket_layer.h"
#include "error.h"
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <errno.h>

int main(void) {
    printf("Starting UDP server...\n");
    int socket = udp_server_init(CS202_DEFAULT_IP, CS202_DEFAULT_PORT, 5);
    if (socket < 0) {
        printf("Failed to init server.\n");
        return socket;
    }
    
    printf("Server listening on %s:%d\n", CS202_DEFAULT_IP, CS202_DEFAULT_PORT);
    
    while (1)
    {
        char buffer[2048];
        struct sockaddr_in client_addr;
        
        ssize_t bytes_read = udp_read(socket, buffer, 2048, &client_addr);

        if (bytes_read < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // harmless timeout
                continue;
            } else {
                perror("recvfrom failed");
                break; // exit the loop on actual error
            }
        }

        buffer[bytes_read] = '\0';

        printf("Received message from %s:%d: %s\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer);

        strcpy(buffer, "214");
        udp_send(socket, buffer, strlen(buffer) + 1, &client_addr);
        printf("Sending message to %s:%d: %s\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), buffer);
        
    }

    return 0;
}

