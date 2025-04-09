#include "ring.h"
#include <stdlib.h>
#include "node_list.h"

int ring_init(ring_t *ring){
    if (ring == NULL)
    {
        return ERR_INVALID_ARGUMENT;
    }
    ring->nodes = malloc(sizeof(node_t*));
    return get_nodes(ring);
}

void ring_free(ring_t *ring){
    if (ring == NULL)
    {
        return;
    }
    node_list_free(ring);
}
