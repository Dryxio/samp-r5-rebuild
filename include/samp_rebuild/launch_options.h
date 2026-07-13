#ifndef SAMP_REBUILD_LAUNCH_OPTIONS_H
#define SAMP_REBUILD_LAUNCH_OPTIONS_H

#include <stddef.h>

#define SAMP_REBUILD_LAUNCH_VALUE_CAPACITY 257
#define SAMP_REBUILD_PORT_CAPACITY 16

typedef struct SampLaunchOptions {
    int mode_c;
    int mode_d;
    char host[SAMP_REBUILD_LAUNCH_VALUE_CAPACITY];
    char port[SAMP_REBUILD_PORT_CAPACITY];
    char nickname[SAMP_REBUILD_LAUNCH_VALUE_CAPACITY];
    char value_z[SAMP_REBUILD_LAUNCH_VALUE_CAPACITY];
    unsigned long value_l;
    int has_value_l;
    int has_value_z;
    unsigned int unknown_switches;
} SampLaunchOptions;

int samp_launch_options_parse(
    const char *command_line,
    SampLaunchOptions *options,
    char *error,
    size_t error_capacity
);

#endif
