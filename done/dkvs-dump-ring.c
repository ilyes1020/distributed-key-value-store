#include "node.h"
#include "ring.h"
#include "socket_layer.h"
#include "config.h"
#include "hashtable.h"

#include <unistd.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <errno.h>
#include <stdlib.h>

#define TIMEOUT 1
#define PORT_MAX_LEN 5
#define SIZE_T_STRLEN 32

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
    printf("\n");
    
    int socket = get_socket(TIMEOUT);
    if (socket < 0) {
        ring_free(&ring);
        return socket;
    }
    Htable_t* htable = Htable_construct(ring.size);
    for (size_t i = 0; i < ring.size; i++) {
        node_t serv = ring.nodes[i];
        print_server("", &serv, ": ");

        
        char key_buf[INET_ADDRSTRLEN + 1 + PORT_MAX_LEN];
        snprintf(key_buf, sizeof(key_buf), "%s:%d", inet_ntoa(serv.addr_s.sin_addr), ntohs(serv.addr_s.sin_port));
        
        dkvs_value_t visited_server_idx = Htable_get_value(htable, key_buf);
        
        // check if the server is already in the hashtable
        if (visited_server_idx != NULL) {
            printf("node %zu has same server as node %s\n", i, visited_server_idx);     
            printf("\n");
            free(visited_server_idx);
            continue;
        }

        char idx_str[SIZE_T_STRLEN];
        snprintf(idx_str, sizeof(idx_str), "%zu", i);
        err = Htable_add_value(htable, key_buf, idx_str);
        if (err != ERR_NONE) {
            break;
        }

        // send the empty (0 size) message
        ssize_t bytes_sent = udp_send(socket, "", 0, &serv.addr_s);

        if (bytes_sent < 0) {
            // print an error message in case of unsuccessful sending
            err = (int) bytes_sent;
            fprintf(stderr, "Error sending to node %zu: ERR %d\n", i, err);
            printf("\n");
            continue;
        }

        struct sockaddr_in from_addr;
        char buf[MAX_MSG_SIZE];
        // print the server address

        errno = 0;

        // print all the received messages
        while (errno != EAGAIN) {
            errno = 0;
            ssize_t bytes_read = udp_read(socket, buf, MAX_MSG_SIZE, &from_addr);

            if (bytes_read < 0) {
                if (errno != EAGAIN) {
                    fprintf(stderr, "Error reading from socket: ERR %zd\n", bytes_read);
                    continue;
                }
                break;
            }
            if (memcmp(&from_addr, &serv.addr_s, sizeof(struct sockaddr_in)) != 0) {
                print_server("/!\\ FROM ", &serv, ":\n");
            }
            printf("\n%s", buf);
        }
        printf("\n");
    }
    Htable_free(&htable);
    close(socket);
    ring_free(&ring);

    return err;
}
