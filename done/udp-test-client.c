#include "socket_layer.h"
#include "error.h"
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "config.h"

int main(void) {
    
    unsigned int i;
    printf("What int value do you want to send?\n");
    scanf("%u", &i);
    

    int socket = get_socket(TIMEOUT);
    if (socket == ERR_NETWORK) {
        return socket;
    }
    
    struct sockaddr_in sock_addr;
    int err = get_server_addr(CS202_DEFAULT_IP, CS202_DEFAULT_PORT, &sock_addr);
    if (err != ERR_NONE) {
        return err;
    }

    // OPERATIONS =============================
    // Send message
    char message[MAX_MSG_SIZE];
    snprintf(message, sizeof(message), "%u", i);
    ssize_t sent_bytes = udp_send(socket, message, strlen(message) + 1, &sock_addr);
    if (sent_bytes < 0)
    {
        printf("Fail to send the message.\n");
        return (int)sent_bytes;
    }
    printf("Sending message to %s:%d: %u\n", CS202_DEFAULT_IP, CS202_DEFAULT_PORT, i);

    // Wait for ack
    char buf[MAX_MSG_SIZE];
    struct sockaddr_in from_addr;
    ssize_t read_bytes = udp_read(socket, buf, sizeof(buf), &from_addr); 
    if (read_bytes < 0)
    {
        printf("No response from the server. (timeout ?)\n");
        return (int)read_bytes;
    }
    buf[read_bytes] = '\0';
    printf("Received response: %s\n", buf);

    close(socket);
    return 0;
}

