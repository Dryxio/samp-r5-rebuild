#include "samp_rebuild/state_bridge.h"

#include <string.h>

#define EXPECTED_FILE_SIZE_LOW 14383616UL
#define EXPECTED_FILE_SIZE_HIGH 0UL
#define EXPECTED_MODULE_BASE 0x00400000UL
#define EXPECTED_IMAGE_SIZE 0x01177000UL
#define EXPECTED_OPTIONAL_MAGIC 0x010bU
#define EXPECTED_MACHINE 0x014cU

#define WIN_MEM_COMMIT 0x00001000UL
#define WIN_MEM_IMAGE 0x01000000UL
#define WIN_PAGE_READWRITE 0x00000004UL
#define WIN_PAGE_EXECUTE_READ 0x00000020UL
#define WIN_PAGE_GUARD 0x00000100UL
#define WIN_PAGE_NOACCESS 0x00000001UL

static const unsigned char g_expected_signature[SAMP_STATE_BRIDGE_SIGNATURE_LENGTH] = {
    0x89, 0x35, 0xc0, 0xd4, 0xc8, 0x00, 0xb8, 0x01, 0x00, 0x00,
    0x00, 0x0f, 0xa2, 0x89, 0x55, 0x74, 0xb8, 0x00, 0x00, 0x00,
    0x80, 0x0f, 0xa2, 0x3d, 0x00, 0x00, 0x00, 0x80, 0x76, 0x0c
};

const unsigned char *samp_state_bridge_expected_signature(void)
{
    return g_expected_signature;
}

int samp_state_bridge_signature_matches(
    const unsigned char *signature,
    size_t signature_length
)
{
    if (signature == NULL || signature_length != SAMP_STATE_BRIDGE_SIGNATURE_LENGTH) {
        return 0;
    }
    return memcmp(signature, g_expected_signature, SAMP_STATE_BRIDGE_SIGNATURE_LENGTH) == 0;
}

int samp_state_bridge_host_matches(
    unsigned long file_size_low,
    unsigned long file_size_high,
    unsigned long module_base,
    unsigned long image_size,
    unsigned int optional_magic,
    unsigned int machine
)
{
    return file_size_low == EXPECTED_FILE_SIZE_LOW &&
        file_size_high == EXPECTED_FILE_SIZE_HIGH &&
        module_base == EXPECTED_MODULE_BASE &&
        image_size == EXPECTED_IMAGE_SIZE &&
        optional_magic == EXPECTED_OPTIONAL_MAGIC &&
        machine == EXPECTED_MACHINE;
}

int samp_state_bridge_region_contains(
    unsigned long region_base,
    unsigned long region_size,
    unsigned long address,
    unsigned long length
)
{
    unsigned long offset;

    if (region_size == 0 || length == 0 || address < region_base) {
        return 0;
    }
    offset = address - region_base;
    if (offset >= region_size) {
        return 0;
    }
    return length <= region_size - offset;
}

int samp_state_bridge_signature_page_matches(
    unsigned long state,
    unsigned long type,
    unsigned long protection
)
{
    unsigned long executable_readable;

    if (state != WIN_MEM_COMMIT || type != WIN_MEM_IMAGE) {
        return 0;
    }
    if ((protection & (WIN_PAGE_GUARD | WIN_PAGE_NOACCESS)) != 0) {
        return 0;
    }
    executable_readable = protection & 0xffUL;
    return executable_readable == WIN_PAGE_EXECUTE_READ;
}

int samp_state_bridge_state_page_matches(
    unsigned long state,
    unsigned long type,
    unsigned long protection
)
{
    if (state != WIN_MEM_COMMIT || type != WIN_MEM_IMAGE) {
        return 0;
    }
    if ((protection & (WIN_PAGE_GUARD | WIN_PAGE_NOACCESS)) != 0) {
        return 0;
    }
    return (protection & 0xffUL) == WIN_PAGE_READWRITE;
}
