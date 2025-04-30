#include "dkvs-client-cmds.h"
#include "error.h"
#include "client.h"
#include "config.h"
#include "network.h"
#include "args.h"
#include <string.h>
#include <stdlib.h>

int cli_client_cat(client_t *client, int argc, char **argv) {
    // Check for NULL pointers
    if (client == NULL || argv == NULL) {
        return ERR_INVALID_ARGUMENT;
    }

    // Validate the number of arguments
    if (argc < 2) {
        printf("FAIL\n");
        return ERR_INVALID_COMMAND;
    }

    // Invalid argument if keys exceed MAX_MSG_ELEM_SIZE in length.
    for (size_t i = 0; i < argc; i++) {
        if (strlen(argv[i]) > MAX_MSG_ELEM_SIZE) {
            return ERR_INVALID_ARGUMENT;
        }
    }

    char concat[MAX_MSG_ELEM_SIZE] = {0}; // Initialize buffer to contain the concatenated value
    for (size_t i = 0; i < argc - 1; i++) {
        // Fetch the value for the key at pos i
        dkvs_value_t value = NULL;
        int error_code = network_get(client, argv[i], &value);
        if (error_code != ERR_NONE) {
            printf("FAIL\n");
            return error_code;
        }

        // Check that concatenating this value will not exceed MAX_MSG_ELEM_SIZE.
        if (strlen(concat) + strlen(value) >= MAX_MSG_ELEM_SIZE) {
            free(value); // Free the memory allocated by network_get before returning
            return ERR_INVALID_ARGUMENT;
        }

        strncat(concat, value, strlen(value));
        free(value); // Free the allocated memory after using it
    }

    // Add the key/value to the network
    int error_code = network_put(client, argv[argc - 1], concat);
    if (error_code != ERR_NONE) {
        printf("FAIL\n");
        return error_code;
    }

    printf("OK\n");
    return error_code;

}