#include "node_list.h"
#include "node.h"
#include "config.h"
#include <stdlib.h>

typedef struct node_list{
    node_t* nodes;
    size_t size;
    size_t capacity;
} node_list_t;

int node_list_add(node_list_t *list, node_t node){
    if (list == NULL)
    {
        return ERR_INVALID_ARGUMENT;
    }

    if (list->size + 1 > list->capacity) {
        size_t new_capacity = list->capacity == 0 ? 1 : list->capacity * 2;
        node_t *new_nodes = realloc(list->nodes, new_capacity * sizeof(node_t));
        if (new_nodes == NULL) {
            return ERR_OUT_OF_MEMORY;
        }
        list->nodes = new_nodes;
        list->capacity = new_capacity;
    }
    list->nodes[list->size++] = node;
    
    return ERR_NONE;
}

void node_list_free(node_list_t *list){
    for (size_t i = 0; i < list->size; i++)
    {
        free(list->nodes[i].address);
    }
    free(list->nodes);  
    free(list);
}

int get_nodes(node_list_t *nodes) {
    if (nodes == NULL) {
        return ERR_INVALID_ARGUMENT;
    }

    size_t DKVS_DEFAULT_ID = 0;    // Unused for now

    node_t node;
    int err = node_init(&node, DKVS_DEFAULT_IP, DKVS_DEFAULT_PORT, DKVS_DEFAULT_ID);
    if (err != ERR_NONE) {
        return err;
    }

    return node_list_add(nodes, node);
}


