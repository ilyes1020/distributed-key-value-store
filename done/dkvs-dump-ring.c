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
#define PORT_MAX_LEN 5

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
    Htable_t* htable = Htable_construct(ring.size);
    for (size_t i = 0; i < ring.size; i++)
    {
        node_t serv = ring.nodes[i];
        
        char key_buf[INET_ADDRSTRLEN + 1 + PORT_MAX_LEN];
        snprintf(key_buf, sizeof(key_buf), "%s:%d", inet_ntoa(serv.addr_s.sin_addr), ntohs(serv.addr_s.sin_port));
        
        dkvs_value_t last_same_serv_node = Htable_get_value(htable, key_buf);
        
        // check if the server is already in the hashtable
        char idx_str[ring.size];
        snprintf(idx_str, sizeof(idx_str), "%zu", i);
        Htable_add_value(htable, key_buf, idx_str);

        print_server("", &serv, "");    

        if (last_same_serv_node != NULL) {
            printf("node %zu has same server as node %s", i, last_same_serv_node);
            continue;
        }

        puts("\n");

        // send the empty (0 size) message
        err = udp_send(socket, "", 0, &serv.addr_s);
        if (err < 0) {
            // print an error message in case of unsuccessful sending
            fprintf("Error sending to node %zu: %d\n", i, err);
            continue;
        }

        struct sockaddr_in from_addr;
        char buf[MAX_MSG_SIZE];
        err = udp_read(socket, buf, MAX_MSG_SIZE, &from_addr);
        // print the server address
        if (memcmp(&from_addr, &serv, sizeof(from_addr)) != 0) {
            print_server("/!\\ FROM ", &serv, buf);
            puts(":\n");
        }

        errno = 0;

        // print all the received messages
        while (errno != EAGAIN) {
            err = udp_read(socket, buf, MAX_MSG_SIZE, &from_addr);
            if (err < 0) {
                fprintf(stderr, "Error reading from socket: %d\n", err);
                continue;
            }

            
        }
        printf("\n");
    }
    

    return 0;
}
