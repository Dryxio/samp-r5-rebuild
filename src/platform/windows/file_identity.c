#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "samp_rebuild/file_identity.h"
#include "samp_rebuild/sha256.h"

int samp_file_sha256(
    const char *path,
    char *hex_digest,
    size_t digest_capacity,
    unsigned long *size_low,
    unsigned long *size_high
)
{
    HANDLE file;
    SampSha256Context context;
    unsigned char digest[SAMP_SHA256_DIGEST_SIZE];
    unsigned char buffer[65536];
    DWORD read_count;
    DWORD high;
    DWORD low;
    int success;

    if (path == NULL || hex_digest == NULL || digest_capacity < SAMP_SHA256_HEX_SIZE) {
        return 0;
    }

    file = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
        NULL
    );
    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }

    high = 0;
    SetLastError(NO_ERROR);
    low = GetFileSize(file, &high);
    if (low == INVALID_FILE_SIZE && GetLastError() != NO_ERROR) {
        CloseHandle(file);
        return 0;
    }

    samp_sha256_init(&context);
    success = 1;
    do {
        read_count = 0;
        if (!ReadFile(file, buffer, sizeof(buffer), &read_count, NULL)) {
            success = 0;
            break;
        }
        if (read_count != 0) {
            samp_sha256_update(&context, buffer, read_count);
        }
    } while (read_count != 0);
    CloseHandle(file);

    if (!success) {
        return 0;
    }
    samp_sha256_final(&context, digest);
    samp_sha256_hex(digest, hex_digest);
    if (size_low != NULL) {
        *size_low = low;
    }
    if (size_high != NULL) {
        *size_high = high;
    }
    return 1;
}
