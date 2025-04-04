#include "args.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

int max_of_two(int a, int b) {
    return (a > b) ? a : b;
}

int min_of_two(int a, int b) {
    return (a < b) ? a : b;
}


int parse_opt_args(args_t *args, size_t supported_args, int *argc, char ***rem_argv) {
    // Check for NULL parameters
    if (args == NULL || argc == NULL || rem_argv == NULL) {
        return ERR_INVALID_ARGUMENT;
    }
    
    // We accept to have argc at 0 and **rem_argv to be NULL
    if (*argc > 0 && (*rem_argv == NULL || **rem_argv == NULL)) {
        return ERR_INVALID_ARGUMENT;
    }

    // Initialize with trivial values
    args->total_servers = 0;
    args->get_needed = 0;
    args->put_needed = 0;

    char **new_argv = *rem_argv;
    int new_argc = 0;
    int i = 0;

    int n_flag_value = 0;
    int r_flag_value = 0;
    int w_flag_value = 0;

    while (i < *argc) {
        if (strcmp(new_argv[i], "--") == 0) {
            i++; // Skip "--"
            break;
        }

        if (strcmp(new_argv[i], "-n") == 0 && (supported_args & TOTAL_SERVERS) && n_flag_value == 0) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND; // Missing value

            if (strcmp(new_argv[i + 1], "0") == 0)
            {
                return ERR_INVALID_COMMAND;
            }

            char *endptr;
            n_flag_value = strtol(new_argv[i + 1], &endptr, 10);
            if (*endptr == '\0' && n_flag_value > 0) {
                args->total_servers = n_flag_value;
                i += 2;
            } else {
                return ERR_INVALID_COMMAND; // Invalid value
            }
        } else if (strcmp(new_argv[i], "-r") == 0 && (supported_args & GET_NEEDED) && r_flag_value == 0) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND;

            if (strcmp(new_argv[i + 1], "0") == 0)
            {
                return ERR_INVALID_COMMAND;
            }
            
            char *endptr;
            r_flag_value = strtol(new_argv[i + 1], &endptr, 10);
            if (*endptr == '\0' && r_flag_value > 0) {
                // If -n flag declared and smaller than -r flag, invalid
                if (n_flag_value != 0 && n_flag_value < r_flag_value)
                {
                    return ERR_INVALID_COMMAND;
                }
                                    
                args->get_needed = r_flag_value;
                i += 2;
            } else {
                return ERR_INVALID_COMMAND; // Invalid value
            }
        } else if (strcmp(new_argv[i], "-w") == 0 && (supported_args & PUT_NEEDED) && w_flag_value == 0) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND;

            if (strcmp(new_argv[i + 1], "0") == 0)
            {
                return ERR_INVALID_COMMAND;
            }

            
            char *endptr;
            w_flag_value = strtol(new_argv[i + 1], &endptr, 10);
            if (*endptr == '\0' && w_flag_value > 0) {
                // If -n flag declared and smaller than -w flag, invalid
                if (n_flag_value != 0 && n_flag_value < w_flag_value)
                {
                    return ERR_INVALID_COMMAND;
                }
                
                args->put_needed = w_flag_value;
                i += 2;
            } else {
                return ERR_INVALID_COMMAND; // Invalid value
            }
        } else {
            return ERR_INVALID_COMMAND; // Positional argument before "--"
        }
    }

    

    // If -n flag not declared, but -r or -w declared, we take the max between r and w
    if (n_flag_value == 0 && (r_flag_value != 0 || w_flag_value != 0)){
        args->total_servers = max_of_two(args->get_needed, args->put_needed);
    }

    // If no argument is given, the total_servers are the default value
    else if (n_flag_value == 0 && r_flag_value == 0 && w_flag_value == 0){
        args->total_servers = DKVS_DEFAULT_N;
    }

    if (w_flag_value == 0) {
        args->put_needed = min_of_two(args->total_servers, DKVS_DEFAULT_W);

    }

    if (r_flag_value == 0) {
        args->get_needed = min_of_two(args->total_servers, DKVS_DEFAULT_R);
    }

    // Set *rem_argv to point to the first positional argument (or to the end if none)
    *argc = *argc - i;
    *rem_argv = new_argv + i;
    return ERR_NONE;
}
