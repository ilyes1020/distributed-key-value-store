#include "dkvs-client-cmds.h"
#include "error.h"
#include <string.h>
#include "client.h"
#include "network.h"
#include "args.h"
#include "config.h"
#define RED "\033[31m"

int cli_client_put(client_t *client, int argc, char **argv){
    if (client == NULL ||
        argv == NULL ||
        argc != 2 ||
        strlen(argv[0]) > MAX_MSG_ELEM_SIZE ||
        strlen(argv[1]) > MAX_MSG_ELEM_SIZE
    )
    {
        return ERR_INVALID_ARGUMENT;
    }

    int error_code = network_put(client, argv[0], argv[1]);
    if (error_code == ERR_NONE){
        printf(RED"OK\n");
    }
    else {
        printf(RED"FAIL\n");
    }
    return error_code;
}