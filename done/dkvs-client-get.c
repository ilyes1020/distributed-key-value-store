#include "dkvs-client-cmds.h"
#include "error.h"
#include <string.h>
#include "client.h"
#include "config.h"
#include "network.h"
#include "args.h"
#include <stdlib.h>

int cli_client_get(client_t *client, int argc, char **argv){
    if (client == NULL ||
        argv == NULL ||
        argc > 1 ||
        strlen(argv[0]) > MAX_MSG_ELEM_SIZE)
    {
        return ERR_INVALID_ARGUMENT;
    }

    if (argc == 0)
    {
        return ERR_NONE;
    }
    
    dkvs_value_t value = NULL;
    int error_code = network_get(client, argv[0], &value); 
    if (error_code == ERR_NONE){
        printf("OK ");
        printf("%s\n", value);
    }
    else{
        printf("FAIL\n");
    }
    free(value); // free the memory allocated by network_get()
    return error_code;
}