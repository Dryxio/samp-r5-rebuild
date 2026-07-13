#include "samp_rebuild/sha256.h"

#include <string.h>

static const unsigned int k_constants[64] = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U,
    0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
    0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U,
    0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
    0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
    0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
    0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
    0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
    0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U,
    0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U,
    0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
    0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U,
    0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
    0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U
};

static unsigned int rotate_right(unsigned int value, unsigned int count)
{
    return (value >> count) | (value << (32U - count));
}

static unsigned int read_big_endian(const unsigned char *value)
{
    return ((unsigned int)value[0] << 24) |
        ((unsigned int)value[1] << 16) |
        ((unsigned int)value[2] << 8) |
        (unsigned int)value[3];
}

static void write_big_endian(unsigned char *output, unsigned int value)
{
    output[0] = (unsigned char)(value >> 24);
    output[1] = (unsigned char)(value >> 16);
    output[2] = (unsigned char)(value >> 8);
    output[3] = (unsigned char)value;
}

static void transform(SampSha256Context *context, const unsigned char block[64])
{
    unsigned int words[64];
    unsigned int a;
    unsigned int b;
    unsigned int c;
    unsigned int d;
    unsigned int e;
    unsigned int f;
    unsigned int g;
    unsigned int h;
    unsigned int s0;
    unsigned int s1;
    unsigned int choice;
    unsigned int majority;
    unsigned int temporary1;
    unsigned int temporary2;
    unsigned int index;

    for (index = 0; index < 16; ++index) {
        words[index] = read_big_endian(block + index * 4);
    }
    for (index = 16; index < 64; ++index) {
        s0 = rotate_right(words[index - 15], 7) ^
            rotate_right(words[index - 15], 18) ^
            (words[index - 15] >> 3);
        s1 = rotate_right(words[index - 2], 17) ^
            rotate_right(words[index - 2], 19) ^
            (words[index - 2] >> 10);
        words[index] = words[index - 16] + s0 + words[index - 7] + s1;
    }

    a = context->state[0];
    b = context->state[1];
    c = context->state[2];
    d = context->state[3];
    e = context->state[4];
    f = context->state[5];
    g = context->state[6];
    h = context->state[7];

    for (index = 0; index < 64; ++index) {
        s1 = rotate_right(e, 6) ^ rotate_right(e, 11) ^ rotate_right(e, 25);
        choice = (e & f) ^ ((~e) & g);
        temporary1 = h + s1 + choice + k_constants[index] + words[index];
        s0 = rotate_right(a, 2) ^ rotate_right(a, 13) ^ rotate_right(a, 22);
        majority = (a & b) ^ (a & c) ^ (b & c);
        temporary2 = s0 + majority;
        h = g;
        g = f;
        f = e;
        e = d + temporary1;
        d = c;
        c = b;
        b = a;
        a = temporary1 + temporary2;
    }

    context->state[0] += a;
    context->state[1] += b;
    context->state[2] += c;
    context->state[3] += d;
    context->state[4] += e;
    context->state[5] += f;
    context->state[6] += g;
    context->state[7] += h;
}

void samp_sha256_init(SampSha256Context *context)
{
    context->state[0] = 0x6a09e667U;
    context->state[1] = 0xbb67ae85U;
    context->state[2] = 0x3c6ef372U;
    context->state[3] = 0xa54ff53aU;
    context->state[4] = 0x510e527fU;
    context->state[5] = 0x9b05688cU;
    context->state[6] = 0x1f83d9abU;
    context->state[7] = 0x5be0cd19U;
    context->bit_count_low = 0;
    context->bit_count_high = 0;
    context->buffer_size = 0;
    memset(context->buffer, 0, sizeof(context->buffer));
}

void samp_sha256_update(SampSha256Context *context, const void *data, size_t length)
{
    const unsigned char *input;
    unsigned int old_low;
    size_t copy_size;

    input = (const unsigned char *)data;
    old_low = context->bit_count_low;
    context->bit_count_low += (unsigned int)(length << 3);
    if (context->bit_count_low < old_low) {
        ++context->bit_count_high;
    }
    context->bit_count_high += (unsigned int)(length >> 29);

    while (length > 0) {
        copy_size = 64U - context->buffer_size;
        if (copy_size > length) {
            copy_size = length;
        }
        memcpy(context->buffer + context->buffer_size, input, copy_size);
        context->buffer_size += (unsigned int)copy_size;
        input += copy_size;
        length -= copy_size;

        if (context->buffer_size == 64U) {
            transform(context, context->buffer);
            context->buffer_size = 0;
        }
    }
}

void samp_sha256_final(SampSha256Context *context, unsigned char digest[SAMP_SHA256_DIGEST_SIZE])
{
    static const unsigned char padding[64] = { 0x80 };
    unsigned char length_bytes[8];
    unsigned int saved_low;
    unsigned int saved_high;
    unsigned int padding_size;
    unsigned int index;

    saved_low = context->bit_count_low;
    saved_high = context->bit_count_high;
    padding_size = context->buffer_size < 56U ?
        56U - context->buffer_size : 120U - context->buffer_size;
    samp_sha256_update(context, padding, padding_size);
    write_big_endian(length_bytes, saved_high);
    write_big_endian(length_bytes + 4, saved_low);
    samp_sha256_update(context, length_bytes, sizeof(length_bytes));

    for (index = 0; index < 8; ++index) {
        write_big_endian(digest + index * 4, context->state[index]);
    }
    memset(context, 0, sizeof(*context));
}

void samp_sha256_hex(const unsigned char digest[SAMP_SHA256_DIGEST_SIZE], char output[SAMP_SHA256_HEX_SIZE])
{
    static const char digits[] = "0123456789abcdef";
    unsigned int index;

    for (index = 0; index < SAMP_SHA256_DIGEST_SIZE; ++index) {
        output[index * 2] = digits[digest[index] >> 4];
        output[index * 2 + 1] = digits[digest[index] & 0x0f];
    }
    output[SAMP_SHA256_HEX_SIZE - 1] = '\0';
}
