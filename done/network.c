/**
 * @file network.c
 * @brief Implementation of network.h
 *
 */

#include "network.h"
#include "error.h"
#include "ring.h"

#ifdef DEBUG
// for INET address printing (inet_ntoa(() and ntohs())
#include <arpa/inet.h>
#endif

#include <assert.h>
#include <stdbool.h>
#include <netinet/in.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> // for close()

#include "args.h"
#include "socket_layer.h"
#include "config.h"
#include "client.h"
#include "node.h"
#include "node_list.h"

/**
 * @brief (helper) Increment the count of a value in the hashtable and check if quorum is reached.
 * 
 * @param response_table The hashtable storing counts of received values.
 * @param value The received value to increment the count for.
 * @param quorum The quorum value (R) to check against.
 * @return 1 if the quorum is reached for the value, 0 otherwise.
 */

static int increment_quorum(Htable_t* response_table, dkvs_value_t value, size_t quorum);

// ======================================================================
static int server_get_send(int fd, struct sockaddr_in server_addr, dkvs_const_key_t key)
{
    M_REQUIRE_NON_NULL(key);
    if (strlen(key) > MAX_MSG_ELEM_SIZE) return ERR_INVALID_ARGUMENT;

    debug_printf("server_get_send(): asking for key \"%s\" to %s:%d\n",
                 key, inet_ntoa(server_addr.sin_addr), ntohs(server_addr.sin_port));
    
    if (udp_send(fd, key, strlen(key), &server_addr) != (ssize_t)strlen(key)) {
        return ERR_NETWORK;
    }
    return ERR_NONE;
}

// ======================================================================
static int server_get_recv(int fd, dkvs_value_t* value)
{
    M_REQUIRE_NON_NULL(value);

    char buf[MAX_MSG_ELEM_SIZE];
    struct sockaddr_in from_addr;
    int err = ERR_NONE;
    ssize_t read_bytes = udp_read(fd, buf, sizeof(buf), &from_addr);
    debug_printf("read_bytes: %ld\n", read_bytes);
    if (read_bytes < 0) {
        err = (int) read_bytes;
    }
    else if (read_bytes == 1 && buf[0] == '\0') {
        err = ERR_NOT_FOUND;
    }
    else if (memchr(buf, '\0', (size_t) read_bytes) != NULL) {
        err = ERR_NETWORK;
    }
    else {
        strncpy(*value, buf, (size_t) read_bytes);
        (*value)[read_bytes] = '\0'; // Null-terminate the string
        buf[read_bytes] = '\0'; //Null-terminate for debug_printf
    }
    debug_printf("server_get_recv(): read \"%s\" (size: %ld)\n", buf, read_bytes);
    return err;
}

// ======================================================================
int network_get(const client_t* client, dkvs_const_key_t key, dkvs_key_t* value) {
    M_REQUIRE_NON_NULL(client);
    M_REQUIRE_NON_NULL(key);
    M_REQUIRE_NON_NULL(value);
    if (strlen(key) > MAX_MSG_ELEM_SIZE) return ERR_INVALID_ARGUMENT;

    node_list_t node_list; // Will be allocated by ring_get_nodes_for_key()
    int err = ring_get_nodes_for_key(&client->ring, &node_list, client->args.total_servers, key);
    if (err != ERR_NONE) {
        node_list_free(&node_list);
        return err;
    }
    Htable_t* response_table = Htable_construct(node_list.size);
    char* temp_value = malloc(MAX_MSG_ELEM_SIZE + 1);
    if (temp_value == NULL) {
        node_list_free(&node_list);
        Htable_free(&response_table);
        return ERR_OUT_OF_MEMORY;
    }

    int sockets[node_list.size];
    for (size_t i = 0; i < node_list.size; i++) {
        
        struct sockaddr_in current_node_addr = node_list.nodes[i].addr_s;

        sockets[i] = get_socket(TIMEOUT);
        if (sockets[i] < 0) {
            continue;
        }

        // Send the key to the server
        err = server_get_send(sockets[i], current_node_addr, key);
        if (err != ERR_NONE) {
            close(sockets[i]);
            sockets[i] = -1;
        }
    }
    for (size_t i = 0; i < node_list.size; i++) {
        if (sockets[i] > 0) {
            // Receive the value from the server
            err = server_get_recv(sockets[i], &temp_value);
            if (err == ERR_NONE) {
                // Increment the count of the received value
                if (increment_quorum(response_table, temp_value, client->args.get_needed) == 1) {
                    // If quorum is reached, clean up and return the value
                    Htable_free(&response_table);
                    node_list_free(&node_list);
                    *value = temp_value;
                    for (size_t j = 0; j < node_list.size; j++) {
                        if (sockets[j] > 0) {
                            close(sockets[j]);
                        }
                    }
                    
                    return ERR_NONE; // Success
                }
            }
        }
    }
    // Free the node list and return get failure
    Htable_free(&response_table);
    node_list_free(&node_list);
    
    free(temp_value);

    for (size_t i = 0; i < node_list.size; i++)
    {
        if (sockets[i] > 0) {
            close(sockets[i]);
        }
    }
    
    // Arrived to the end without error nor reaching the quorum : ERR_NOT_FOUND
    return err == ERR_NONE ? ERR_NOT_FOUND : err;
}

// ======================================================================
static int server_put_send(int fd, struct sockaddr_in server_addr,
    dkvs_const_key_t key, dkvs_const_value_t value)
{
    M_REQUIRE_NON_NULL(key);
    M_REQUIRE_NON_NULL(value);
    
    size_t key_len = strlen(key);
    size_t value_len = strlen(value);
    size_t msg_len = key_len + 1 + value_len;
    if (msg_len > MAX_MSG_SIZE) {
        return ERR_INVALID_ARGUMENT;
    }
    
    debug_printf("server_put_send(): sending \"%s\" --> \"%s\" to %s:%d\n",
        key, value,
        inet_ntoa(server_addr.sin_addr), ntohs(server_addr.sin_port));
        
        
        char buf[MAX_MSG_SIZE];
        memcpy(buf, key, key_len);
        buf[key_len] = '\0'; // Null character delimiter
        memcpy(buf + key_len + 1, value, value_len);
        
    if ((size_t)udp_send(fd, buf, msg_len, &server_addr) != msg_len) {
        return ERR_NETWORK;
    }
    
    return ERR_NONE;
}

// ======================================================================
int network_put(const client_t* client, dkvs_const_key_t key, dkvs_const_value_t value)
{
    M_REQUIRE_NON_NULL(client);
    M_REQUIRE_NON_NULL(key);
    M_REQUIRE_NON_NULL(value);
    if (strlen(key)   > MAX_MSG_ELEM_SIZE) return ERR_INVALID_ARGUMENT;
    if (strlen(value) > MAX_MSG_ELEM_SIZE) return ERR_INVALID_ARGUMENT;
    
    node_list_t node_list; // Will be allocated by ring_get_nodes_for_key()
    int err = ring_get_nodes_for_key(&client->ring, &node_list, client->args.total_servers, key);
    if (err == ERR_NONE) {
        size_t quorum = client->args.put_needed;
        size_t put_counter = 0;
        for (size_t i = 0; i < node_list.size && put_counter < quorum; i++) {
            
            struct sockaddr_in current_node_addr = node_list.nodes[i].addr_s;
            err = server_put_send(client->socket, current_node_addr, key, value);
            if (err == ERR_NONE) {
                
                // Receive the write ACK from the server
                char ack_buf[MAX_MSG_ELEM_SIZE];
                struct sockaddr_in from_addr;
                ssize_t read_bytes = udp_read(client->socket, ack_buf, sizeof(ack_buf), &from_addr); 
                if (read_bytes < 0) {
                    err = (int) read_bytes;
                } else {
                    put_counter++;
                }
                debug_printf("network_put(): got reply: %ld\n", read_bytes);
            }
        }
    }

    node_list_free(&node_list);
    return err;
}

static int increment_quorum(Htable_t* response_table, dkvs_value_t value, size_t quorum) {
    // Allocate current_count
    dkvs_value_t current_count = Htable_get_value(response_table, value);
    
    char new_count[2] = "\x01";
    if (current_count != NULL) {
        new_count[0] = current_count[0] + 1;
    }

    free(current_count);

    // Add the value to the response table
    int err = Htable_add_value(response_table, value, new_count);
    if (err != ERR_NONE) {
        return 0;
    }

    // Check if we have reached the quorum
    return ((size_t)new_count[0] >= quorum) ? 1 : 0;
}
