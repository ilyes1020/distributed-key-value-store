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
 * @param quorum The quorum value (R/W) to check against.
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
    ssize_t read_bytes = udp_read(fd, buf, sizeof(buf), &from_addr);
    if (read_bytes < 0) {
        return (int) read_bytes;
    }

    if (read_bytes == 1 && buf[0] == '\0') {
        return ERR_NOT_FOUND;
    }

    if (memchr(buf, '\0', read_bytes) != NULL) {
        return ERR_NETWORK;
    }
    
    strncpy(*value, buf, read_bytes);
    (*value)[read_bytes] = '\0'; // Null-terminate the string

    debug_printf("server_get_recv(): read \"%s\" (size: %ld)\n",  *value, read_bytes);
    return ERR_NONE;
}

// ======================================================================
int network_get(const client_t* client, dkvs_const_key_t key, dkvs_key_t* value)
{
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
    for (size_t i = 0; i < node_list.size; i++) {
        
        struct sockaddr_in current_node_addr = node_list.nodes[i].addr_s;
        
        // Send the key to the server
        if (server_get_send(client->socket, current_node_addr, key) == ERR_NONE) {
            
            // Receive the value from the server
            if (server_get_recv(client->socket, value) == ERR_NONE) {
                if (increment_quorum(response_table, *value, client->args.get_needed) == 1) {
                    Htable_free(response_table);
                    node_list_free(&node_list);
                    return ERR_NONE; // Success
                }
            }
        }
    }

    // Free the node list and return get failure
    node_list_free(&node_list);
    return ERR_NETWORK;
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
    int err = ring_get_nodes_for_key(&client->ring, &node_list, client->ring.size, key);
    if (err == ERR_NONE) {

        for (size_t i = 0; i < node_list.size; i++) {
            
            struct sockaddr_in current_node_addr = node_list.nodes[i].addr_s;
            
            if (server_put_send(client->socket, current_node_addr, key, value) == ERR_NONE) {
                
                // Receive the write ACK from the server
                char ack_buf[MAX_MSG_ELEM_SIZE];
                struct sockaddr_in from_addr;
                ssize_t read_bytes = udp_read(client->socket, ack_buf, sizeof(ack_buf), &from_addr); 
                if (read_bytes < 0) {
                    err = (int) read_bytes;
                }
                debug_printf("network_put(): got reply: \"%s\"\n",
                    ack_buf);
            }
        }
    }

    node_list_free(&node_list);
    return err;
}

static int increment_quorum(Htable_t* response_table, dkvs_value_t value, size_t quorum) {
    dkvs_value_t current_count = Htable_get_value(response_table, value);
    
    char new_count[2] = "\x01";
    if (current_count != NULL) {
        new_count[0] = current_count[0] + 1;
    }

    // Add the value to the response table
    int err = Htable_add_value(response_table, value, new_count);
    if (err != ERR_NONE) {
        return 0;
    }

    // Check if we have reached the quorum
    return (new_count[0] >= quorum) ? 1 : 0;
}