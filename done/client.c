#include "client.h"
#include "args.h"
#include "socket_layer.h"
#include <unistd.h>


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
    int error = parse_opt_args(&client->args, supported_args, argc, argv);

    if (error != ERR_NONE) {
        return error; // Return error if argument parsing fails
    }

    // Initialize the client's ring structure
    error = ring_init(&client->ring);

    if (error != ERR_NONE) {
        return error; // Return error if ring initialization fails
    }

    int socket = get_socket(TIMEOUT);

    if (socket < 0) {
        ring_free(&client->ring); // Clean up the ring structure
        return socket; // Return error if socket creation fails
    }

    client->socket = socket; // Store the socket file descriptor
    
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

    close(client->socket);
}


