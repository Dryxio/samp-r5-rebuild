#ifndef SAMP_REBUILD_SHA256_H
#define SAMP_REBUILD_SHA256_H

#include <stddef.h>

#define SAMP_SHA256_DIGEST_SIZE 32
#define SAMP_SHA256_HEX_SIZE 65

typedef struct SampSha256Context {
    unsigned int state[8];
    unsigned int bit_count_low;
    unsigned int bit_count_high;
    unsigned int buffer_size;
    unsigned char buffer[64];
} SampSha256Context;

void samp_sha256_init(SampSha256Context *context);
void samp_sha256_update(SampSha256Context *context, const void *data, size_t length);
void samp_sha256_final(SampSha256Context *context, unsigned char digest[SAMP_SHA256_DIGEST_SIZE]);
void samp_sha256_hex(const unsigned char digest[SAMP_SHA256_DIGEST_SIZE], char output[SAMP_SHA256_HEX_SIZE]);

#endif
