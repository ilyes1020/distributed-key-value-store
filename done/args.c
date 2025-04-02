#include "args.h"
#include "error.h"
#include <stdlib.h>
#include <math.h>

int max_of_three(int a, int b, int c) {

    int max = a;
    if (b > max) {
        max = b;
    }
    if (c > max) {
        max = c;
    }
    return max;
}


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

    int n_flag_value = 0;
    int r_flag_value = 0;
    int w_flag_value = 0;

    while (i < *argc) {
        if (strcmp(new_argv[i], "--") == 0) {
            found_dash_dash = 1;
            i++; // Skip "--"
            break;
        }

        if (strcmp(new_argv[i], "-n") == 0 && (supported_args & TOTAL_SERVERS) && n_flag_value == 0) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND; // Missing value

            if (strcmp(new_argv[i + 1], "0") == 0)
            {
                return ERR_INVALID_COMMAND;
            }

            n_flag_value = atoi(new_argv[i + 1]);
            if (n_flag_value != 0)
            {
                args->total_servers = n_flag_value;
                i += 2;
            }else {
                i += 1;
            }
        } else if (strcmp(new_argv[i], "-r") == 0 && (supported_args & GET_NEEDED) && r_flag_value == 0) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND;

            if (strcmp(new_argv[i + 1], "0") == 0)
            {
                return ERR_INVALID_COMMAND;
            }
            
            r_flag_value = atoi(new_argv[i + 1]);
            if (r_flag_value != 0) {

                // If -n flag declared and smaller than -r flag, invalid
                if (n_flag_value != 0 && n_flag_value < r_flag_value)
                {
                    return ERR_INVALID_COMMAND;
                }

                args->get_needed = r_flag_value;
                i += 2;
            }else {
                i += 1;
            }
        } else if (strcmp(new_argv[i], "-w") == 0 && (supported_args & PUT_NEEDED) && w_flag_value == 0) {
            if (i + 1 >= *argc) return ERR_INVALID_COMMAND;

            if (strcmp(new_argv[i + 1], "0") == 0)
            {
                return ERR_INVALID_COMMAND;
            }

            w_flag_value = atoi(new_argv[i + 1]);
            if (w_flag_value != 0) {

                // If -n flag declared and smaller than -w flag, invalid
                if (n_flag_value != 0 && n_flag_value < w_flag_value)
                {
                    return ERR_INVALID_COMMAND;
                }

                args->put_needed = w_flag_value;
                i += 2;
            }else {
                i += 1;
            }
        } else {
            return ERR_INVALID_COMMAND; // Positional argument before "--"
        }
    }

    

    // If -n flag not declared, but -r or -w declared, we take the max between r and w
    if (n_flag_value == 0 && (r_flag_value != 0 || w_flag_value != 0)){
        args->total_servers = max_of_three(args->total_servers, args->get_needed, args->put_needed);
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
