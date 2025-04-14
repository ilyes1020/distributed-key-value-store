#include "args.h"
#include "error.h"
#include "util.h"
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
    
    // We accept argc at 0 and **rem_argv being NULL.
    if (*argc > 0 && (*rem_argv == NULL || **rem_argv == NULL)) {
        return ERR_INVALID_ARGUMENT;
    }

    // Initialize with trivial values
    args->total_servers = 0;
    args->get_needed = 0;
    args->put_needed = 0;

    char **new_argv = *rem_argv;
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
            if (i + 1 >= *argc) {
                return ERR_INVALID_COMMAND; // Missing value
            }

            if (strcmp(new_argv[i + 1], "0") == 0) {
                return ERR_INVALID_COMMAND;
            }

            n_flag_value = atouint32(new_argv[i + 1]);
            if (n_flag_value == 0) {
                return ERR_INVALID_COMMAND;
            }

            args->total_servers = n_flag_value;
            i += 2;
        } else if (strcmp(new_argv[i], "-r") == 0 && (supported_args & GET_NEEDED) && r_flag_value == 0) {
            if (i + 1 >= *argc) {
                return ERR_INVALID_COMMAND; // Missing value
            }

            if (strcmp(new_argv[i + 1], "0") == 0) {
                return ERR_INVALID_COMMAND;
            }
            
            r_flag_value = atouint32(new_argv[i + 1]);
            if (r_flag_value == 0) {
                return ERR_INVALID_COMMAND;
            }

            // If -n flag declared and is smaller than -r flag, invalid
            if (n_flag_value != 0 && n_flag_value < r_flag_value) {
                return ERR_INVALID_COMMAND;
            }
                                    
            args->get_needed = r_flag_value;
            i += 2;
        } else if (strcmp(new_argv[i], "-w") == 0 && (supported_args & PUT_NEEDED) && w_flag_value == 0) {
            if (i + 1 >= *argc)
                return ERR_INVALID_COMMAND; // Missing value

            if (strcmp(new_argv[i + 1], "0") == 0) {
                return ERR_INVALID_COMMAND;
            }
            
            w_flag_value = atouint32(new_argv[i + 1]);
            if (w_flag_value == 0) {
                return ERR_INVALID_COMMAND;
            }
            
            // If -n flag declared and is smaller than -w flag, invalid
            if (n_flag_value != 0 && n_flag_value < w_flag_value) {
                return ERR_INVALID_COMMAND;
            }
                
            args->put_needed = w_flag_value;
            i += 2;
        } else {
            return ERR_INVALID_COMMAND; // Positional argument before "--"
        }
    }

    // If -n flag not declared, but -r or -w declared, we take the max between r and w
    if (n_flag_value == 0 && (r_flag_value != 0 || w_flag_value != 0)) {
        args->total_servers = max_of_two(args->get_needed, args->put_needed);
    }
    // If no option is given, total_servers default
    else if (n_flag_value == 0 && r_flag_value == 0 && w_flag_value == 0) {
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