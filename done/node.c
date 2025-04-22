#include "node.h"
#include <string.h>
#include <stdlib.h>


int node_init(node_t *node, const char *ip, uint16_t port, size_t node_id){
    if (node == NULL || ip == NULL) {
        return ERR_INVALID_ARGUMENT;
    }
    node->addr = strdup(ip);
    if (node->addr == NULL)
    {
        return ERR_OUT_OF_MEMORY;
    }
    
    node->port = port;
    
    // build the canonical string "<IP> <Port> <Node-ID>"
    char buf[64];
    int len = snprintf(buf, sizeof(buf), "%s %hu %zu", ip, port, node_id);
    // compute SHA1 of that string
    SHA1((const unsigned char*)buf, (size_t)len, node->sha);
    return ERR_NONE;
}

void node_end(node_t *node){
    if (node == NULL)
    {
        return;
    }
    free(node->addr);
    node->addr = NULL;
}

int node_cmp_sha(const node_t *first, const node_t *second){
    return memcmp(first->sha, second->sha, SHA_DIGEST_LENGTH);
}

int node_cmp_server_addr(const node_t *first, const node_t *second){
    return 0;
}