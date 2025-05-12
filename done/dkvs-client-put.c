#include "dkvs-client-cmds.h"
#include "error.h"
#include <string.h>
#include "client.h"
#include "network.h"
#include "args.h"
#include "config.h"

int cli_client_put(client_t *client, int argc, char **argv) {
    // Validate input parameters
    if (client == NULL || argv == NULL) {
        return ERR_INVALID_ARGUMENT; // Invalid client or argument array
    }

    // Check that there are exactly two arguments and they fit the size limit
    if (argc != 2 || 
        strlen(argv[0]) > MAX_MSG_ELEM_SIZE || 
        strlen(argv[1]) > MAX_MSG_ELEM_SIZE) {
        return ERR_INVALID_ARGUMENT; // Invalid number of arguments or argument too long
    }

    // Perform the network put
    int error_code = network_put(client, argv[0], argv[1]);

    // Print result
    if (error_code == ERR_NONE) {
        printf("OK\n"); // Indicate success
    } else {
        printf("FAIL\n"); // Indicate failure
    }

    // Return the error code from network put
    return error_code;
}
