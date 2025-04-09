#include "client.h"
#include "args.h"

int client_init(client_t *client,
                size_t supported_args,
                int *argc,
                char ***argv) {

    if (client == NULL || argc == NULL || argv == NULL || *argv == NULL)
    {
        return ERR_INVALID_ARGUMENT;
    }
    
    //Parse the command line arguments
    int error_1 = parse_opt_args(&client->args, supported_args, argc, argv);

    if (error_1 != ERR_NONE) {
        return error_1;
    }

    // Initialize the client's ring
    int error_2 = ring_init(&client->ring);

    if (error_2 != ERR_NONE) {
        return error_2;
    }

    return ERR_NONE;
}

void client_end(client_t *client){
    if (client == NULL)
    {
        return;
    }
    
    ring_free(&client->ring);
}


