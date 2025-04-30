#include "client.h"
#include "args.h"

int client_init(client_t *client,
                size_t supported_args,
                int *argc,
                char ***argv) {
    // Validate input parameters
    if (client == NULL || argc == NULL || argv == NULL || *argv == NULL)
    {
        return ERR_INVALID_ARGUMENT;
    }
    
    // Parse the command-line arguments
    int error_1 = parse_opt_args(&client->args, supported_args, argc, argv);

    if (error_1 != ERR_NONE) {
        return error_1; // Return error if argument parsing fails
    }

    // Initialize the client's ring structure
    int error_2 = ring_init(&client->ring);

    if (error_2 != ERR_NONE) {
        return error_2; // Return error if ring initialization fails
    }

    // Initialization successful
    return ERR_NONE;
}

void client_end(client_t *client) {
    // Validate input parameter
    if (client == NULL) {
        return; // Nothing to clean up if client is NULL
    }
    
    // Free the resources associated with the ring structure
    ring_free(&client->ring);
}


