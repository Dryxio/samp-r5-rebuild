#include "samp_rebuild/launch_options.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define TOKEN_CAPACITY 512

static void set_error(char *error, size_t capacity, const char *message)
{
    size_t length;

    if (error == NULL || capacity == 0) {
        return;
    }
    length = strlen(message);
    if (length >= capacity) {
        length = capacity - 1;
    }
    memcpy(error, message, length);
    error[length] = '\0';
}

static const char *next_token(
    const char *cursor,
    char *token,
    size_t capacity,
    int *truncated
)
{
    int quoted;
    size_t length;

    while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
        ++cursor;
    }
    if (*cursor == '\0') {
        token[0] = '\0';
        return NULL;
    }

    quoted = 0;
    if (*cursor == '"') {
        quoted = 1;
        ++cursor;
    }

    length = 0;
    while (*cursor != '\0') {
        if (quoted) {
            if (*cursor == '"') {
                ++cursor;
                break;
            }
        }
        else if (isspace((unsigned char)*cursor)) {
            break;
        }

        if (length + 1 < capacity) {
            token[length++] = *cursor;
        }
        else {
            *truncated = 1;
        }
        ++cursor;
    }
    token[length] = '\0';

    while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
        ++cursor;
    }
    return cursor;
}

static int copy_value(char *destination, size_t capacity, const char *value)
{
    size_t length;

    length = strlen(value);
    if (length >= capacity) {
        return 0;
    }
    memcpy(destination, value, length + 1);
    return 1;
}

static int read_switch_value(
    const char **cursor,
    const char *switch_token,
    char *value,
    size_t value_capacity,
    char *error,
    size_t error_capacity
)
{
    char next[TOKEN_CAPACITY];
    const char *source;
    int truncated;

    source = switch_token + 2;
    if (*source == '\0') {
        truncated = 0;
        *cursor = next_token(*cursor, next, sizeof(next), &truncated);
        if (*cursor == NULL || truncated || next[0] == '\0') {
            set_error(error, error_capacity, "missing or oversized switch value");
            return 0;
        }
        source = next;
    }

    if (!copy_value(value, value_capacity, source)) {
        set_error(error, error_capacity, "switch value exceeds fixed capacity");
        return 0;
    }
    return 1;
}

int samp_launch_options_parse(
    const char *command_line,
    SampLaunchOptions *options,
    char *error,
    size_t error_capacity
)
{
    const char *cursor;
    char token[TOKEN_CAPACITY];
    char value[TOKEN_CAPACITY];
    char *number_end;
    unsigned long numeric;
    int truncated;
    int option;

    if (command_line == NULL || options == NULL) {
        set_error(error, error_capacity, "null parser input");
        return 0;
    }

    memset(options, 0, sizeof(*options));
    set_error(error, error_capacity, "");

    truncated = 0;
    cursor = next_token(command_line, token, sizeof(token), &truncated);
    if (cursor == NULL || truncated) {
        set_error(error, error_capacity, "missing or oversized executable token");
        return 0;
    }

    while (cursor != NULL && *cursor != '\0') {
        truncated = 0;
        cursor = next_token(cursor, token, sizeof(token), &truncated);
        if (truncated) {
            set_error(error, error_capacity, "oversized command-line token");
            return 0;
        }
        if (token[0] == '\0') {
            break;
        }
        if ((token[0] != '-' && token[0] != '/') || token[1] == '\0') {
            continue;
        }

        option = tolower((unsigned char)token[1]);
        if (option == 'c') {
            options->mode_c = 1;
            options->mode_d = 0;
            continue;
        }
        if (option == 'd') {
            options->mode_d = 1;
            options->mode_c = 0;
            continue;
        }

        if (option == 'h') {
            if (!read_switch_value(&cursor, token, options->host, sizeof(options->host), error, error_capacity)) {
                return 0;
            }
        }
        else if (option == 'p') {
            if (!read_switch_value(&cursor, token, options->port, sizeof(options->port), error, error_capacity)) {
                return 0;
            }
        }
        else if (option == 'n') {
            if (!read_switch_value(&cursor, token, options->nickname, sizeof(options->nickname), error, error_capacity)) {
                return 0;
            }
        }
        else if (option == 'z') {
            if (!read_switch_value(&cursor, token, options->value_z, sizeof(options->value_z), error, error_capacity)) {
                return 0;
            }
            options->has_value_z = 1;
        }
        else if (option == 'l') {
            if (!read_switch_value(&cursor, token, value, sizeof(value), error, error_capacity)) {
                return 0;
            }
            number_end = NULL;
            numeric = strtoul(value, &number_end, 10);
            if (number_end == value || *number_end != '\0') {
                set_error(error, error_capacity, "switch l is not numeric");
                return 0;
            }
            options->value_l = numeric;
            options->has_value_l = 1;
        }
        else {
            ++options->unknown_switches;
        }
    }

    if (!options->mode_c && !options->mode_d) {
        set_error(error, error_capacity, "neither client nor alternate mode was selected");
        return 0;
    }
    if (options->mode_c) {
        if (options->host[0] == '\0' || options->port[0] == '\0' || options->nickname[0] == '\0') {
            set_error(error, error_capacity, "client mode requires host, port, and nickname");
            return 0;
        }
        number_end = NULL;
        numeric = strtoul(options->port, &number_end, 10);
        if (number_end == options->port || *number_end != '\0' || numeric == 0 || numeric > 65535) {
            set_error(error, error_capacity, "port is outside 1..65535");
            return 0;
        }
    }
    return 1;
}
