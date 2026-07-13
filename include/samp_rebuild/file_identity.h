#ifndef SAMP_REBUILD_FILE_IDENTITY_H
#define SAMP_REBUILD_FILE_IDENTITY_H

#include <stddef.h>

int samp_file_sha256(
    const char *path,
    char *hex_digest,
    size_t digest_capacity,
    unsigned long *size_low,
    unsigned long *size_high
);

#endif
