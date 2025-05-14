#include "dkvs-client-cmds.h"
#include "error.h"
#include "client.h"
#include "config.h"
#include "network.h"
#include "args.h"
#include <string.h>
#include <stdlib.h>

int cli_client_get(client_t *client, int argc, char **argv)
{
    // Validate input parameters
    if (client == NULL || argv == NULL)
    {
        return ERR_INVALID_ARGUMENT; // Invalid client or argument array
    }

    // Ensure only one argument is provided and its length is within limits
    if (argc > 1 || (argc > 0 && strlen(argv[0]) > MAX_MSG_ELEM_SIZE))
    {
        return ERR_INVALID_ARGUMENT; // Too many arguments or argument too long
    }

    // If no arguments are provided, return success (nothing to do)
    if (argc == 0)
    {
        return ERR_NONE;
    }

    // Initialize value to store the result of the get
    dkvs_value_t value = NULL;

    // Perform the network get
    int error_code = network_get(client, argv[0], &value);

    // Handle the result of the get
    if (error_code == ERR_NONE) {
        printf("OK ");         // Indicate success
        printf("%s\n", value); // Print the retrieved value
    }
    else {
        printf("FAIL\n"); // Indicate failure
    }
    if (value != NULL) {
        free(value); // Free the memory allocated by network_get
    }
    
    // Return the error code from network_get
    return error_code;
}
