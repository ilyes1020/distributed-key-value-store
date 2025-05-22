#include "node.h"
#include "ring.h"
#include "socket_layer.h"
#include "config.h"

#include <stdio.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <errno.h>

#define TIMEOUT 1

// ======================================================================
static void print_sockaddr_in(const struct sockaddr_in* addr_s)
{
    printf("%s:%d", inet_ntoa(addr_s->sin_addr),
           ntohs(addr_s->sin_port)
          );
}

// ======================================================================
static void print_server(const char*   prefix,
                         const node_t* node,
                         const char*   suffix
                        )
{
    if (prefix) fputs(prefix, stdout);
    print_sockaddr_in(&node->addr_s);
    if (suffix) fputs(suffix, stdout);
}

// ======================================================================
int main(void)
{
    ring_t ring;
    int err = ring_init(&ring);
    if (err != ERR_NONE) {
        fprintf(stderr, "Error initializing ring: %d\n", err);
        return err;
    }

    printf("Ring nodes:\n");
    node_list_print(&ring);
    int socket = get_socket(TIMEOUT);
    if (socket < 0) {
        ring_free(&ring);
        return socket;
    }
    for (size_t i = 0; i < ring.size; i++)
    {
        node_t serv = ring.nodes[i];
        err = udp_send(socket, "", 0, &serv.addr_s);
        if (err < 0) {
            fprintf("Error sending to node %zu: %d\n", i, err);
            continue;
        }
        struct sockaddr_in from_addr;
        char buf[MAX_MSG_SIZE];
        err = udp_read(socket, buf, MAX_MSG_SIZE, &from_addr);
        if (memcmp(&from_addr, &serv, sizeof(from_addr)) == 0) {
            print_server("", &serv, ":\n");    
        }
        else {
            print_server("/!\\ FROM ", &serv, buf);
        }
        printf("storing %s key-value pairs:\n", buf);
        errno = 0;

        while (errno != EAGAIN) {
            err = udp_read(socket, buf, MAX_MSG_SIZE, &from_addr);
            if (err < 0) {
                fprintf(stderr, "Error reading from socket: %d\n", err);
                continue;
            }

            
        }
        
    }
    

    return 0;
}
