#include "dkvs-client-cmds.h"
#include "error.h"
#include <string.h>
#include "client.h"
#include "config.h"
#include "network.h"
#include "args.h"
#include <stdlib.h>

int cli_client_find(client_t *client, int argc, char **argv){
    // Check for NULL pointers
    if (client == NULL || argv == NULL) {
        return ERR_INVALID_ARGUMENT;
    }

    // Validate the number of arguments
    if (argc != 2) {
        printf("ERROR: Invalid command\n");
        printf("[+ help text]\n");
        return ERR_INVALID_COMMAND;
    }

    // Invalid argument if keys exceed MAX_MSG_ELEM_SIZE in length.
    if (strlen(argv[0]) > MAX_MSG_ELEM_SIZE || strlen(argv[1]) > MAX_MSG_ELEM_SIZE) {
        return ERR_INVALID_ARGUMENT;
    }

    // Fetch the value for the first key
    dkvs_value_t value1 = NULL;
    int error_code = network_get(client, argv[0], &value1);
    if (error_code != ERR_NONE) {
        printf("FAIL\n");
        printf("ERROR: Not found\n[+ help text]\n");
        return error_code;
    }

    // Fetch the value for the second key
    dkvs_value_t value2 = NULL;
    error_code = network_get(client, argv[1], &value2);
    if (error_code != ERR_NONE) {
        free(value1); // free value1 allocated by network_get in case of failure
        printf("FAIL\n");
        printf("ERROR: Not found\n[+ help text]\n");
        return error_code;
    }

    // Find the position of value2 within value1 using strstr.
    char *found_pos = strstr(value1, value2);

    // the position within the first value is 
    // the pointer to the substring minus the pointer to the first value
    int position = found_pos ? (int)(found_pos - value1) : -1;
    
    // Print success message with the calculated position.
    printf("OK %d\n", position);
    
    // Free memory allocated by network_get.
    free(value1);
    free(value2);
    
    return ERR_NONE;
}

