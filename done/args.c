#include "args.h"
#include "error.h"
#include <stdlib.h>


int parse_opt_args(args_t *args, size_t supported_args, int *argc, char ***rem_argv) {
    // Check for NULL parameters
    if (args == NULL || argc == NULL || rem_argv == NULL || *rem_argv == NULL || **rem_argv == NULL) {
        return ERR_INVALID_ARGUMENT;
    }

    if (*argc < 1) return ERR_INVALID_COMMAND; // Must have at least <command>

    // Initialize with default values
    args->total_servers = DKVS_DEFAULT_N;
    args->get_needed = DKVS_DEFAULT_R;
    args->put_needed = DKVS_DEFAULT_W;

    char **new_argv = *rem_argv;
    int new_argc = 0;
    int i = 1; // Start after <command>

    int found_dash_dash = 0; // Flag to check "--"

    while (i < *argc) {
        if (strcmp(new_argv[i], "--") == 0) {
            found_dash_dash = 1;
            i++; // Skip "--"
            break;
        }

        if (strcmp(new_argv[i], "-n") == 0 && (supported_args & TOTAL_SERVERS)) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND; // Missing value
            int value = atoi(new_argv[i + 1]);
            if (value != 0)
            {
                args->total_servers = value;
                i += 2;
            }else {
                i += 1;
            }
        } else if (strcmp(new_argv[i], "-r") == 0 && (supported_args & GET_NEEDED)) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND;
            int value = atoi(new_argv[i + 1]);
            if (value != 0) {
                args->get_needed = value;
                i += 2;
            }else {
                i += 1;
            }
        } else if (strcmp(new_argv[i], "-w") == 0 && (supported_args & PUT_NEEDED)) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND;
            int value = atoi(new_argv[i + 1]);
            if (value != 0) {
                args->put_needed = value;
                i += 2;
            }else {
                i += 1;
            }
        } else {
            return ERR_INVALID_COMMAND; // Positional argument before "--"
        }
    }

    if (!found_dash_dash) return ERR_INVALID_COMMAND; // "--" is required

    // Copy remaining positional arguments
    while (i < *argc) {
        new_argv[new_argc++] = new_argv[i++];
    }

    *argc = new_argc;
    // Reallocate memory for rem_argv to fit the new number of arguments
    char **temp = realloc(*rem_argv, new_argc * sizeof(char *));
    if (temp == NULL) {
        return ERR_OUT_OF_MEMORY; // Handle allocation failure
    }
    
    *rem_argv = temp; // Point to the resized array
    return ERR_NONE;
}
