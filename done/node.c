#include "node.h"


int node_init(node_t *node, const char *ip, uint16_t port, size_t node_id){
    if (node == NULL || ip == NULL) {
        return ERR_INVALID_ARGUMENT;
    }
    node->addr = ip;
    return ERR_NONE;
}

void node_end(node_t *node){
    return;
}

int node_cmp_sha(const node_t *first, const node_t *second){
    return 0;
}

int node_cmp_server_addr(const node_t *first, const node_t *second){
    return 0;
}