#include "ring.h"

int ring_init(ring_t *ring){
    if (ring == NULL)
    {
        return ERR_INVALID_ARGUMENT;
    }
    
    get_nodes(ring);
}

void ring_free(ring_t *ring){
    if (ring == NULL)
    {
        return ERR_INVALID_ARGUMENT;
    }
    node_list_free(ring);
}
