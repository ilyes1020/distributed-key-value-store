/**
 * @file dkvs-server.c
 * @brief server waiting for requests from the DKVS clients
 *
 */

#include "error.h"
#include "config.h" // MAX_MSG_SIZE
#include "hashtable.h"
#include "socket_layer.h"

#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>

#define HTABLE_SIZE 256

// ======================================================================
static int server_get(int fd, dkvs_const_key_t key,
                      const struct sockaddr_in *client, const Htable_t* table)
{
    M_REQUIRE_NON_NULL(key);
    M_REQUIRE_NON_NULL(client);
    M_REQUIRE_NON_NULL(table);

    debug_printf("server get for key \"%s\"\n", key);

    ssize_t ret = 0;
    dkvs_value_t value = Htable_get_value(table, key);

    // Handle the case where the value is NULL
    char empty_value[1] = "";
    const char* response = (value == NULL) ? empty_value : value;
    size_t response_size = (value == NULL) ? 1 : strlen(response);

    // Send the response back to the client
    ssize_t ret = udp_send(fd, response, response_size, client);

    debug_printf("server_get(): sending \"%s\" (size: %ld)\n",
                 response, strlen(response));
    
    return ret < 0 ? (int) ret : ERR_NONE;
}

// ======================================================================
static int server_put(int fd, dkvs_const_key_t key, dkvs_const_value_t value,
                      const struct sockaddr_in *client, Htable_t* table)
{
    M_REQUIRE_NON_NULL(key);
    M_REQUIRE_NON_NULL(value);
    M_REQUIRE_NON_NULL(client);
    M_REQUIRE_NON_NULL(table);

    debug_printf("server put for \"%s\" --> \"%s\":\n", key, value);

    ssize_t ret = 0;
    ret = Htable_add_value(table, key, value);
    if (ret != ERR_NONE) {
        ret = udp_send(fd, NULL, 0, client);
    }
    else
    {
        char empty_value[1] = "";
        ret = udp_send(fd, empty_value, sizeof(empty_value), client);
        debug_printf("server_put(): sending \"%s\" (size: %ld)\n",
            empty_value, sizeof(empty_value));
    }

    

    return ret < 0 ? (int) ret : ERR_NONE;
}

// ======================================================================
static int out(int error_code)
{
    if (error_code != ERR_NONE) {
        fprintf(stderr, "ERROR: %s\n", ERR_MSG(error_code));
    }
    return error_code;
}

// ======================================================================
int main(int argc, char **argv)
{
    int err = ERR_NONE;

    // usage: prog <IP> <port> [<key> <value> ...]
    if ((argc < 3) || (argc % 2 == 0)) return out(ERR_INVALID_COMMAND);

    // --------------- Get port number ---------------
    
    if (argv[2][0] == '-'){
        return out(ERR_INVALID_COMMAND);
    }
    uint16_t port = atouint16(argv[2]);
    if (port == 0) {
        return out(ERR_INVALID_COMMAND);
    }

    // --------------- Lauch UDP server ---------------
    int serv_socket = udp_server_init(argv[1], port, TIMEOUT);
    if (serv_socket < 0) {
        return out(serv_socket);
    }
    
    debug_printf("Server listening on %s:%d\n", argv[1], port);

    // --------------- Init Hash table ---------------
    Htable_t* table = Htable_construct(HTABLE_SIZE);
    if (table == NULL) {
        // maybe add something here (or simply remove that comment)...
        close(serv_socket);
        return out(ERR_OUT_OF_MEMORY);
    }

    // ...to be continued week 11...

    // --------------- Listening loop ---------------
    while (err == ERR_NONE) {
        char buf[MAX_MSG_SIZE];
        struct sockaddr_in client_addr;
        ssize_t bytes_read = udp_read(serv_socket, buf, sizeof(buf), &client_addr);

        // Check for successful read
        if (bytes_read < 0) {
            if (errno == EAGAIN) {
                // harmless timeout
                continue;
            } else {
                err = (int)bytes_read;
            }
        }
        buf[bytes_read] = '\0';
        
        debug_printf("Received: \"%s\" (size: %zu) from %s:%d\n",
                    buf,
                    strlen(buf),
                    inet_ntoa(client_addr.sin_addr),
                    ntohs(client_addr.sin_port));

        char* null_char_ptr = memchr(buf, '\0', (size_t)bytes_read);
        if (null_char_ptr == NULL) {
            server_get(serv_socket, buf, &client_addr, table); // buf in format "<key>"
        }
        else if (strlen(buf) == 0) {
            err = ERR_NOT_FOUND;
        }
        else {
            server_put(serv_socket, buf, null_char_ptr + 1, &client_addr, table); // buf in format "<key>\0<value>"
        }
    }

    // --------------- Garbage collecting ---------------
    if (err != ERR_NONE) {
        // maybe add something here (or simply remove that comment)...
        close(serv_socket);
        Htable_free(&table);
    }

    return out(err);
}
