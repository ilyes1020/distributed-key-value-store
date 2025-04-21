#include "node_list.h"
#include "node.h"
#include "config.h"
#include "util.h"    // for atouint16 and atouint64
#include "error.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int node_list_add(node_list_t *list, node_t node){
    if (list == NULL || node.addr == NULL)
    {
        return ERR_INVALID_ARGUMENT;
    }

    if (list->size + 1 > list->capacity) {
        size_t new_capacity = list->capacity == 0 ? 1 : list->capacity * 2;
        node_t* new_nodes = realloc(list->nodes, new_capacity * sizeof(node_t));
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
    // for (size_t i = 0; i < list->size; i++)
    // {
    //     free(list->nodes[i].address);
    // }
    if (list == NULL)
    {
        return;
    }
    
    free(list->nodes);
    list->nodes = NULL; 
    list->capacity = 0;
    list->size = 0;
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

int get_nodes(node_list_t *nodes) {
    if (nodes == NULL) {
        return ERR_INVALID_ARGUMENT;
    }
    node_list_t temp = { .nodes = NULL, .size = 0, .capacity = 0 };

    FILE *file = fopen(DKVS_SERVERS_LIST_FILENAME, "r");
    if (file == NULL) {
        return ERR_IO;
    }

    char ip_buf[16];
    char port_buf[6];
    char count_buf[21];

    while (1) {
        int ret = fscanf(file, "%15s %5s %20s", ip_buf, port_buf, count_buf);
        if (ret == EOF) {
            if (feof(file)) {
                break;  // End of file reached successfully
            } else {
                fclose(file);
                return ERR_IO;
            }
        }
        if (ret != 3) {
            fclose(file);
            return ERR_INVALID_CONFIG;
        }
        // Reject negative numbers
        if (port_buf[0] == '-' || count_buf[0] == '-') {
            fclose(file);
            return ERR_INVALID_CONFIG;
        }
        // Parse port and node count
        uint16_t port;
        size_t n_nodes;
        
        // Check wether port and count satisfy the conventions (strictly positive) //
        errno = 0;
        uint16_t port = atouint16(port_buf);
        if (errno == ERANGE || port == 0) {
            fclose(file);
            return ERR_INVALID_CONFIG;
        }
        errno = 0;
        uint64_t count = atouint64(count_buf);
        if (errno == ERANGE || n_nodes == 0) {
            fclose(file);
            return ERR_INVALID_CONFIG;
        }
        
        // Add each node
        for (size_t id = 1; id <= n_nodes; id++) {
            char *ip_dup = strdup(ip_buf);
            if (ip_dup == NULL) {
                fclose(file);
                goto rollback;
            }

            node_t node;
            int err = node_init(&node, ip_dup, port, id);
            if (err != ERR_NONE) {
                free(ip_dup);
                fclose(file);
                goto rollback;
            }

            err = node_list_add(&temp, node);
            if (err != ERR_NONE) {
                free(ip_dup);
                fclose(file);
                goto rollback;
            }
        }
    }
    fclose(file);
    *nodes = temp;
    return ERR_NONE;

rollback:
    // Free all nodes in the temporary list
    for (size_t i = 0; i < temp.size; i++) {
        free(temp.nodes[i].addr);
    }
    free(temp.nodes);
    return ERR_OUT_OF_MEMORY;
}


void node_list_sort(node_list_t *list, int (*comparator)(const node_t *, const node_t *)){
    if (list == NULL || list->nodes == NULL || comparator == NULL) {
        return;
    }
    qsort(
        list->nodes, 
        list->size, 
        sizeof(node_t),
        (int (*)(const void*, const void*))comparator
    );
}

