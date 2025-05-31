#include "socket_layer.h"
#include "config.h"
#include "error.h"
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

int main(void) {
    printf("Starting UDP server...\n");

    // Initialize the UDP server socket
    int socket = udp_server_init(CS202_DEFAULT_IP, CS202_DEFAULT_PORT, TIMEOUT);
    if (socket < 0) {
        printf("Failed to init server.\n");
        return socket;
    }
    
    printf("Server listening on %s:%d\n", CS202_DEFAULT_IP, CS202_DEFAULT_PORT);
    
    while (1)
    {
        char received_msg[MAX_MSG_SIZE];
        struct sockaddr_in client_addr;

        // Receive a message from a client
        ssize_t bytes_read = udp_read(socket, received_msg, sizeof(received_msg), &client_addr);
        if (bytes_read < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // harmless timeout
                continue;
            } else {
                perror("recvfrom failed");
                break; // exit the loop on actual error
            }
        }
        // Null-terminate and print received message
        received_msg[bytes_read] = '\0';

        printf("Received message from %s:%d: %s\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), received_msg);

        // Prepare and send an ACK message back to the client
        char msg_to_send[2048];
        snprintf(msg_to_send, sizeof(msg_to_send), "Receiving ACK: %s", received_msg);
        udp_send(socket, msg_to_send, strlen(msg_to_send) + 1, &client_addr);
        printf("Sending message to %s:%d: %s\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), msg_to_send);
        
    }

    close(socket);
    return 0;
}

