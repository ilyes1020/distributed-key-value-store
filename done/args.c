#include "args.h"
#include "error.h"
#include "util.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

int parse_opt_args(args_t *args, size_t supported_args, int *argc, char ***rem_argv) {
    // Check for NULL parameters
    if (args == NULL || argc == NULL || rem_argv == NULL) {
        return ERR_INVALID_ARGUMENT;
    }
    
    // We accept argc at 0 and **rem_argv being NULL.
    if (*argc > 0 && (*rem_argv == NULL || **rem_argv == NULL)) {
        return ERR_INVALID_ARGUMENT;
    }

    // Initialize N R W with trivial values
    args->total_servers = 0;
    args->get_needed = 0;
    args->put_needed = 0;

    char **new_argv = *rem_argv;
    int i = 0;

    // Flags to track if -n, -r, or -w were explicitly set
    uint32_t n_flag_value = 0;
    uint32_t r_flag_value = 0;
    uint32_t w_flag_value = 0;

    // Parse arguments
    while (i < *argc) {
        // Skip "--" (if met) and stop processing optional arguments
        if (strcmp(new_argv[i], "--") == 0) {
            i++; 
            break;
        }
        
        // Handle -n flag if supported
        if (strcmp(new_argv[i], "-n") == 0 && n_flag_value == 0) {
            // Flags must have a specified value, so it cannot be the last arg in argv
            if (i + 1 >= *argc) {
                return ERR_INVALID_COMMAND; // Missing value
            }
            // Flags value must be strictly positive
            if (strcmp(new_argv[i + 1], "0") == 0) {
                return ERR_INVALID_COMMAND;
            }
            
            if (supported_args & TOTAL_SERVERS) {
                // Flags must take an integer convertible string as value
                n_flag_value = atouint32(new_argv[i + 1]);
                if (n_flag_value == 0) {
                    return ERR_INVALID_COMMAND;
                }
                // Correct format, set total_server to the -n flag value
                args->total_servers = n_flag_value;
            }
            
            // Flag handled, now skip it AND its value
            i += 2;
        }
        // Handle -r flag is supported
        else if (strcmp(new_argv[i], "-r") == 0 && r_flag_value == 0) {
            if (i + 1 >= *argc) {
                return ERR_INVALID_COMMAND; // Missing value
            }
            if (strcmp(new_argv[i + 1], "0") == 0) {
                return ERR_INVALID_COMMAND;
            }

            if (supported_args & GET_NEEDED) {
                r_flag_value = atouint32(new_argv[i + 1]);
                if (r_flag_value == 0) {
                    return ERR_INVALID_COMMAND;
                }
                // The -n flag must not be declared and smaller than -r flag
                if (n_flag_value != 0 && n_flag_value < r_flag_value) {
                    return ERR_INVALID_COMMAND;
                }
                if (r_flag_value > UINT8_MAX) {
                    return ERR_INVALID_COMMAND;
                }
                
                // Correct format, set get_needed to the -r flag value
                args->get_needed = r_flag_value;
            }
            
            // Flag handled, now skip it AND its value
            i += 2;
        }
        // Handle -w flag if supported
        else if (strcmp(new_argv[i], "-w") == 0 && w_flag_value == 0) {
            if (i + 1 >= *argc)
                return ERR_INVALID_COMMAND; // Missing value
            if (strcmp(new_argv[i + 1], "0") == 0) {
                return ERR_INVALID_COMMAND;
            }
            
            if (supported_args & PUT_NEEDED) {
                w_flag_value = atouint32(new_argv[i + 1]);
                if (w_flag_value == 0) {
                    return ERR_INVALID_COMMAND;
                }
                // The -n flag must not be declared and smaller than -w flag
                if (n_flag_value != 0 && n_flag_value < w_flag_value) {
                    return ERR_INVALID_COMMAND;
                }
                // Correct format, set put_needed to the -w flag value
                args->put_needed = w_flag_value;
            }
            
            // Flag handled, now skip it AND its value
            i += 2;
        }
        // Invalid argument or unsupported flag
        else {
            return ERR_INVALID_COMMAND;
        }
    }

    // Set default values if -n is not provided
    if (n_flag_value == 0) {
        if (r_flag_value != 0 || w_flag_value != 0) {
            args->total_servers = MAX(args->get_needed, args->put_needed);
        } else {
            args->total_servers = DKVS_DEFAULT_N;
        }
    }

    // -r and -w flags values have to be defaulted, but not greater than the total_server value
    if (r_flag_value == 0) {
        args->get_needed = MIN(args->total_servers, DKVS_DEFAULT_R);
    }
    if (w_flag_value == 0) {
        args->put_needed = MIN(args->total_servers, DKVS_DEFAULT_W);
    }

    // Update argc and rem_argv to point to positional arguments
    *argc = *argc - i;
    *rem_argv = new_argv + i;
    return ERR_NONE;
}
