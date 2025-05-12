#include "dkvs-client-cmds.h"
#include "error.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include "client.h"
#include "config.h"
#include "network.h"
#include "args.h"
#include "util.h"  // for atouint64()

int cli_client_substr(client_t *client, int argc, char **argv) {
    // We assume argv has already been trimmed (only arguments after the "--")
    if (client == NULL || argv == NULL) {
        printf("FAIL\n");
        return ERR_INVALID_ARGUMENT;
    }

    // Command requires exactly 4 parameters: source_key, position, length, destination_key.
    if (argc != 4) {
        printf("FAIL\n");
        return ERR_INVALID_COMMAND;
    }

    // Check that keys do not exceed the maximum allowed size.
    if (strlen(argv[0]) > MAX_MSG_ELEM_SIZE || strlen(argv[3]) > MAX_MSG_ELEM_SIZE) {
        printf("FAIL\n");
        return ERR_INVALID_ARGUMENT;
    }

    // Determine if the position is negative.
    int pos_negative = (argv[1][0] == '-');
    errno = 0;
    
    // Parse the numeric part of the position,
    // using the fact that argv[1] + 1 is a pointer that skips the "-".
    // If the position is negative, we get the absolute value of the position, after the "-".
    uint64_t pos_val = atouint64(pos_negative ? argv[1] + 1 : argv[1]);
    if (errno == ERANGE) {
        printf("FAIL\n");
        return ERR_INVALID_COMMAND;
    }

    // The length parameter must not be negative.
    if (argv[2][0] == '-') {
        printf("FAIL\n");
        return ERR_INVALID_COMMAND;
    }
    errno = 0;
    uint64_t len_val = atouint64(argv[2]);
    if (errno == ERANGE) {
        printf("FAIL\n");
        return ERR_INVALID_COMMAND;
    }

    // Retrieve the value associated with the source key.
    dkvs_value_t src_value = NULL;
    int error_code = network_get(client, argv[0], &src_value);
    if (error_code != ERR_NONE) {
        printf("FAIL\n");
        return error_code;
    }

    size_t src_len = strlen(src_value);
    size_t start_index = 0;

    if (pos_negative) {
        // The absolute position must be > 0 and <= src_len.
        if (pos_val == 0 || pos_val > src_len) {
            free(src_value);
            printf("FAIL\n");
            return ERR_INVALID_COMMAND;
        }
        start_index = src_len - pos_val;
    } else {
        // For a positive position, the position must be >= 0 and < src_len
        if (pos_val >= src_len) {
            free(src_value);
            printf("FAIL\n");
            return ERR_INVALID_COMMAND;
        }
        start_index = pos_val;
    }

    // Ensure that the substring [start_index, start_index + len_val) is within bounds.
    if (start_index + len_val > src_len) {
        free(src_value);
        printf("FAIL\n");
        return ERR_INVALID_COMMAND;
    }

    // Allocate memory for the substring (include space for the null terminator).
    char *substr = malloc(len_val + 1);
    if (substr == NULL) {
        printf("FAIL\n");
        free(src_value);
        return ERR_OUT_OF_MEMORY;
    }

    // If length is greater than 0, copy the substring from the source.
    if (len_val > 0) {
        strncpy(substr, src_value + start_index, len_val);
    }
    substr[len_val] = '\0';

    // Store the substring as the value associated with the destination key.
    error_code = network_put(client, argv[3], substr);
    if (error_code != ERR_NONE) {
        free(src_value);
        free(substr);
        printf("FAIL\n");
        return error_code;
    }
    
    printf("OK\n");

    free(src_value);
    free(substr);
    return ERR_NONE;
}
