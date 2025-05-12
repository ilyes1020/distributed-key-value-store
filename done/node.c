#include "node.h"
#include "socket_layer.h"
#include <string.h>
#include <stdlib.h>

#define BUFFER_SIZE 64

int node_init(node_t *node, const char *ip, uint16_t port, size_t node_id){
    // Validate input arguments
    if (node == NULL || ip == NULL) {
        return ERR_INVALID_ARGUMENT;
    }
    strncpy(node->addr, ip, sizeof(node->addr) - 1);
    node->addr[sizeof(node->addr) - 1] = '\0'; // Ensure null-termination
    
    node->port = port;
    
    // Build the canonical string "<IP> <Port> <Node-ID>"
    char buf[BUFFER_SIZE];
    int len = snprintf(buf, sizeof(buf), "%s %hu %zu", ip, port, node_id);
    // Compute SHA1 of that string
    SHA1((const unsigned char*)buf, (size_t)len, node->sha);

    int err = get_server_addr(ip, port, &(node->addr_s));
    if ( err != ERR_NONE) {
        return err;
    }

    return ERR_NONE;
}

void node_end(node_t *node){
    return; // Do nothing for the moment
}

int node_cmp_sha(const node_t *first, const node_t *second){
    M_REQUIRE_NON_NULL(first);
    M_REQUIRE_NON_NULL(second);
    return memcmp(first->sha, second->sha, SHA_DIGEST_LENGTH);
}

int node_cmp_server_addr(const node_t *first, const node_t *second){
    return 0; // Do nothing for the moment
}
