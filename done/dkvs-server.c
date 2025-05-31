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

#include <unistd.h>
#include <pthread.h>
#include <signal.h>

#define HTABLE_SIZE 256

pthread_mutex_t htable_mutex;

typedef struct {
    int sockfd;
    struct sockaddr_in client_addr;
    char buffer[MAX_MSG_SIZE + 1];
    ssize_t buf_size;
    Htable_t* table;
} client_data_t;

/**
 * @brief Handles a client request in a separate thread.
 *
 * Processes a UDP client request (get, put, or dump) and sends a response.
 * Access to the shared hash table is protected by a mutex.
 * Blocks SIGINT and SIGTERM in this thread.
 * Frees the heap-allocated client_data_t argument before returning.
 *
 * @param args Pointer to client_data_t (socket, client address, buffer, size, table)
 * @return Always NULL.
 */
void* handle_client(void* args);

// ======================================================================
static int server_get(int fd, dkvs_const_key_t key,
                      const struct sockaddr_in *client, const Htable_t* table)
{
    M_REQUIRE_NON_NULL(key);
    M_REQUIRE_NON_NULL(client);
    M_REQUIRE_NON_NULL(table);

    debug_printf("server get for key \"%s\"\n", key);

    ssize_t ret = 0;
    // Allocate value
    dkvs_value_t value = Htable_get_value(table, key);

    // Handle the case where the value is NULL
    char empty_value[1] = "";
    const char* response = (value == NULL) ? empty_value : value;
    size_t response_size = (value == NULL) ? sizeof(empty_value) : strlen(response);

    // Send the response back to the client
    ret = udp_send(fd, response, response_size, client);

    debug_printf("server_get(): sending \"%s\" (size: %zu)\n",
                 response, response_size);
    if (value != NULL) {
        free(value);    
    }    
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
    else {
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
    pthread_mutex_init(&htable_mutex, NULL);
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
        close(serv_socket);
        return out(ERR_OUT_OF_MEMORY);
    }

    for (int i = 3; i < argc ; i += 2) {
        dkvs_const_key_t   key   = argv[i];
        dkvs_const_value_t value = argv[i + 1];

        err = Htable_add_value(table, key, value);
        if (err != ERR_NONE){
            close(serv_socket);
            Htable_free(&table);
            return out(err);
        }
    }
    

    // --------------- Listening loop ---------------
    while (err == ERR_NONE) {

        //===================== Read from clients =====================//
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
        //=============================================================//

        
        //================== Printing debug messages ==================//
        char* null_char_ptr = memchr(buf, '\0', (size_t)bytes_read);
        buf[bytes_read] = '\0'; // Ensure null-termination
        if (null_char_ptr != NULL && (null_char_ptr - buf) < bytes_read - 1) {
            // Format: <key>\0<value>
            debug_printf("Received: \"%s\", \"%s\" (size: %zu) from %s:%d\n",
                   buf,
                   null_char_ptr + 1,
                   (size_t)bytes_read,
                   inet_ntoa(client_addr.sin_addr),
                   ntohs(client_addr.sin_port));
        } else {
            // Format: <key> or empty
            debug_printf("Received: \"%s\" (size: %zu) from %s:%d\n",
                   buf,
                   (size_t)bytes_read,
                   inet_ntoa(client_addr.sin_addr),
                   ntohs(client_addr.sin_port));
        }
        //==============================================================//

        
        //====================== Client data init ======================//
        client_data_t* data = malloc(sizeof(client_data_t));
        if (data == NULL) {
            err = ERR_OUT_OF_MEMORY;
            break;
        }
        memcpy(data->buffer, buf, (size_t) bytes_read);
        data->sockfd = serv_socket;
        data->buf_size = bytes_read;
        data->client_addr = client_addr;
        data->table = table;
        //==============================================================//
        
        
        //=============== Create client handling thread ================//
        pthread_t tid;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
        pthread_create(&tid, &attr, handle_client, data);
        pthread_attr_destroy(&attr);
        //==============================================================//
    }

    // --------------- Garbage collecting ---------------
    if (err != ERR_NONE) {
        close(serv_socket);
        Htable_free(&table);
    }
    pthread_mutex_destroy(&htable_mutex);
    return out(err);
}

void* handle_client(void* args) {

    // Block SIGINT and SIGTERM in this thread to leave them to the main thread
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGINT );
    sigaddset(&mask, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &mask, NULL);

    // Cast the argument to the client_data_t structure
    client_data_t* data = (client_data_t*) args;

    // Debug message: indicate thread start and its ID
    debug_printf("[Thread %lu] Handling client request\n", pthread_self());

    // Ensure the buffer is null-terminated
    data->buffer[data->buf_size] = '\0';

    // Find the first null character in the buffer (used to distinguish get/put/dump)
    char* null_char_ptr = memchr(data->buffer, '\0', (size_t)data->buf_size);
    
    int err = ERR_NONE;

    // Lock the hash-table for thread-safe access
    pthread_mutex_lock(&htable_mutex);

    // Handle "dump" request: if received message size 0 means dump the whole table (in chunks of MAX_MSG_SIZE)
    if (data->buf_size == 0) {
        size_t from = 0;
        size_t to = 0;
        while (to != data->table->size) {
            // Dump a chunk of the table into the buffer
            err = Htable_dump(data->table, from, &to, data->buffer, MAX_MSG_SIZE);
            if (err != ERR_NONE) {
                break;
            }
            // Send the chunk to the client
            ssize_t bytes_sent = udp_send(data->sockfd, data->buffer, strlen(data->buffer) + 1, &data->client_addr);
            if (bytes_sent < 0) {
                err = (int)bytes_sent;
                break;
            }
            from = to;
        }
    }
    // Handle "get" request: no null character in buffer
    else if (null_char_ptr == NULL) {
        server_get(data->sockfd, data->buffer, &data->client_addr, data->table);
    }
    // Handle not found: buffer size 1 (empty string)
    else if (data->buf_size == 1) {
        err = ERR_NOT_FOUND;
    }
    // Handle "put" request: buffer contains key\0value
    else {
        if (strlen(data->buffer) == 0) {
            // Empty key: send 0-sized reply (error)
            udp_send(data->sockfd, "", 0, &data->client_addr);
        }
        else {
            // Normal put: store key-value pair
            server_put(data->sockfd, data->buffer, null_char_ptr + 1, &data->client_addr, data->table);
        }
    }
    // Unlock the hash-table after access
    pthread_mutex_unlock(&htable_mutex);

    // Debug message: indicate thread end and its ID
    debug_printf("[Thread %lu] Done\n", pthread_self());
    // Free the heap-allocated client data
    free(data);
    // Print error if any
    out(err);
    return NULL;
}
