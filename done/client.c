#include "client.h"
#include "args.h"

int client_init(client_t *client,
                size_t supported_args,
                int *argc,
                char ***argv) {
    
    // Initialize the client's ring
    ring_init(client->ring);

    //Parse the command line arguments
    parse_opt_args(client->args, supported_args, argc, argv);
}

void client_end(client_t *client){
    ring_free(client->ring);
}


