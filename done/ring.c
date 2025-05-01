#include "ring.h"
#include "node_list.h"
#include <stdlib.h>
#include <string.h>

int ring_init(ring_t *ring){
    // Validate input arguments
    if (ring == NULL) {
        return ERR_INVALID_ARGUMENT;
    }

    // Initialize the ring with get_nodes
    int error_code = get_nodes(ring);
    if (error_code != ERR_NONE) {
        return error_code;
    }

    // Sort the node list using the SHA-based comparison function
    node_list_sort(ring, node_cmp_sha);
    
    return ERR_NONE;
}

void ring_free(ring_t *ring){
    // Check for null input to avoid undefined behavior
    if (ring == NULL) {   
        return;
    }

    // Simply clean up all memory used by the underlying node list
    node_list_free(ring);
}

int ring_get_nodes_for_key(const ring_t* ring, node_list_t* list, size_t wanted_list_size, dkvs_key_t key) {
    // Validate input arguments
    if (ring == NULL || list == NULL || key == NULL || wanted_list_size == 0) {
        return ERR_INVALID_ARGUMENT;
    }

    // Compute SHA-1 of the key
    unsigned char key_sha[SHA_DIGEST_LENGTH];
    SHA1((const unsigned char*) key, strlen(key), key_sha);

    // Find first node such that node.sha ≥ key_sha
    size_t start_index = 0;
    for (size_t i = 0; i < ring->size; i++) {
        if (memcmp(ring->nodes[i].sha, key_sha, SHA_DIGEST_LENGTH) >= 0) {
            start_index = i;
            break;
        }
    }

    // Collect wanted_list_size distinct servers
    size_t added = 0;
    for (size_t i = 0; added < wanted_list_size && i < ring->size ; i++) {
        size_t index = (start_index + i) % ring->size;
        node_t* candidate = &ring->nodes[index];

        // Check if the server (IP + port) is already in list
        int already_present = 0;
        for (size_t j = 0; j < list->size; ++j) {
            node_t* visited = &list->nodes[j];
            if (strcmp(visited->addr, candidate->addr) == 0 && visited->port == candidate->port) {
                already_present = 1;
                break;
            }
        }

        // Add the node if not already added
        if (!already_present) {                    
            int error_code = node_list_add(list, *candidate);
            if (error_code != ERR_NONE) {
                return error_code;
            }
            added++;
        }
    }
    return ERR_NONE;
}

