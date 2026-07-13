#include "samp_rebuild/sha256.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void check_vector(const char *input, const char *expected)
{
    SampSha256Context context;
    unsigned char digest[SAMP_SHA256_DIGEST_SIZE];
    char hex[SAMP_SHA256_HEX_SIZE];
    size_t index;

    samp_sha256_init(&context);
    for (index = 0; input[index] != '\0'; ++index) {
        samp_sha256_update(&context, input + index, 1);
    }
    samp_sha256_final(&context, digest);
    samp_sha256_hex(digest, hex);
    assert(strcmp(hex, expected) == 0);
}

int main(void)
{
    check_vector("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    check_vector("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    check_vector(
        "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"
    );
    puts("sha256: PASS");
    return 0;
}
