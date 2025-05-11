#include "node_list.h"
#include "node.h"
#include "config.h"
#include "util.h"    // for atouint16 and atouint64
#include "error.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>

#define IP_MAX_DIGIT    15   // 15 IP characters
#define PORT_MAX_DIGIT  5    // 5 digits max (uint16_t < 2^16 - 1 = 65'535)
#define COUNT_MAX_DIGIT 20   // 20 digits max (uint64_t < 2^64 - 1 ~= 1,8 * 10^19)

#define IP_FORMAT "%d.%d.%d.%d %5s %20s" // Format used in fscanf to read the IP address, port and node count

int node_list_add(node_list_t *list, node_t node){

    // Validate input arguments
    if (list == NULL || node.addr == NULL) {
        return ERR_INVALID_ARGUMENT;
    }

    //=============== Increase capacity if needed ===============//
    if (list->size + 1 > list->capacity) {
        
        // Initialize the capacity to 1, and each time we need more capacity, we double it
        size_t new_capacity = list->capacity == 0 ? 1 : list->capacity * 2;

        // Realloc the node array to the new capacity
        node_t* new_nodes = realloc(list->nodes, new_capacity * sizeof(node_t));
        if (new_nodes == NULL) {
            return ERR_OUT_OF_MEMORY;
        }

        // Update the node_list 
        list->nodes = new_nodes;
        list->capacity = new_capacity;
    }

    //=============== Copy the node that we want to add and add the copy to the list ===============//
    node_t node_cpy;
    char *addr_dup = strdup(node.addr);
    if (addr_dup == NULL) {
        return ERR_OUT_OF_MEMORY;
    }
    // Deep copy
    node_cpy.addr = addr_dup;
    node_cpy.port = node.port;
    memcpy(node_cpy.sha, node.sha, SHA_DIGEST_LENGTH);
    
    node_cpy.addr_s = node.addr_s;

    // Add the new node and increment the size
    list->nodes[list->size++] = node_cpy;

    return ERR_NONE;
}

void node_list_free(node_list_t *list){
    if (list == NULL)
    {
        return;
    }
    // Free each node's allocated address
    for (size_t i = 0; i < list->size; i++) {
        free(list->nodes[i].addr);
    }

    // Free the node array
    free(list->nodes);
    list->nodes = NULL; 
    list->capacity = 0;
    list->size = 0;
}

int get_nodes(node_list_t *nodes) {

    // Validate input arguments
    if (nodes == NULL) {
        return ERR_INVALID_ARGUMENT;
    }

    // Initialize the node_list_t
    nodes->nodes = NULL;
    nodes->capacity = 0;
    nodes->size = 0;

    // Open the file in read-only mode
    FILE *file = fopen(DKVS_SERVERS_LIST_FILENAME, "r");
    if (file == NULL) {
        return ERR_IO;
    }

    // Initialize buffers
    int b1, b2, b3, b4 = -1; // Default to -1, leading to an error if not found while parsing.
    char ip_buf[IP_MAX_DIGIT + 1];
    char port_buf[PORT_MAX_DIGIT + 1];
    char count_buf[COUNT_MAX_DIGIT + 1];

    // Read one line at a time, and initialize a node for each line if correctly formatted
    while (1) {
        int ret = fscanf(file, IP_FORMAT, &b1, &b2, &b3, &b4, port_buf, count_buf);
        if (ret == EOF) {
            if (feof(file)) {
                break;
            } else {
                fclose(file);
                node_list_free(nodes);
                return ERR_IO;
            }
        }
        
        // Each IP component must be between 0 and 255
        if (b1 < 0 || b1 > 255 ||
            b2 < 0 || b2 > 255 ||
            b3 < 0 || b3 > 255 ||
            b4 < 0 || b4 > 255 ) {
            fclose(file);
            node_list_free(nodes);
            return ERR_ADDRESS;
        }

        // Handle wrong formats in a line
        if (ret != 6) { // 4 for IP, 1 for port and 1 for count
            fclose(file);
            node_list_free(nodes);
            return ERR_INVALID_CONFIG;
        }

        // Reject negative numbers
        if (port_buf[0] == '-' || count_buf[0] == '-') {
            fclose(file);
            node_list_free(nodes);
            return ERR_INVALID_CONFIG;
        }
        
        // Reconstruct the string to pass to node_init
        snprintf(ip_buf, sizeof(ip_buf), "%d.%d.%d.%d", b1, b2, b3, b4);
        

        // Parse port and node count
        uint16_t port;
        size_t n_nodes;
        
        // Check wether port and count satisfy the conventions (strictly positive)
        errno = 0;
        port = atouint16(port_buf);
        if (errno == ERANGE || port == 0) {
            fclose(file);
            node_list_free(nodes);
            return ERR_INVALID_CONFIG;
        }
        errno = 0;
        n_nodes = atouint64(count_buf);
        if (errno == ERANGE || n_nodes == 0) {
            fclose(file);
            node_list_free(nodes);
            return ERR_INVALID_CONFIG;
        }
        
        // Add each node to the node_list_t with an increasing ID
        for (size_t id = 1; id <= n_nodes; id++) {

            node_t node;
            int err = node_init(&node, ip_buf, port, id);
            if (err != ERR_NONE) {
                fclose(file);
                node_list_free(nodes);
                return err;
            }

            err = node_list_add(nodes, node);
            if (err != ERR_NONE) {
                fclose(file);
                node_list_free(nodes);
                return err;
            }
        }
    }
    fclose(file);
    return ERR_NONE;
}


void node_list_sort(node_list_t *list, int (*comparator)(const node_t *, const node_t *)){
    // Validate input arguments
    if (list == NULL || list->nodes == NULL || comparator == NULL) {
        return;
    }

    // Use quick sort to sort the nodes
    qsort(
        list->nodes, 
        list->size, 
        sizeof(node_t),
        (int (*)(const void*, const void*))comparator
    );
}

void node_list_print(const node_list_t *list)
{
    if (list == NULL) return;

    for (size_t i = 0; i < list->size; ++i) {
        const node_t * const node = list->nodes + i;

        for (size_t j = 0; j < SHA_DIGEST_LENGTH; ++j) {
            printf("%02x", node->sha[j]);
        }

        printf(" (%s %d)\n", inet_ntoa(node->addr_s.sin_addr), ntohs(node->addr_s.sin_port));
    }
}

