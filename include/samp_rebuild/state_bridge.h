#ifndef SAMP_REBUILD_STATE_BRIDGE_H
#define SAMP_REBUILD_STATE_BRIDGE_H

#include <stddef.h>

#define SAMP_STATE_BRIDGE_SIGNATURE_LENGTH 30

const unsigned char *samp_state_bridge_expected_signature(void);

int samp_state_bridge_signature_matches(
    const unsigned char *signature,
    size_t signature_length
);

int samp_state_bridge_host_matches(
    unsigned long file_size_low,
    unsigned long file_size_high,
    unsigned long module_base,
    unsigned long image_size,
    unsigned int optional_magic,
    unsigned int machine
);

int samp_state_bridge_region_contains(
    unsigned long region_base,
    unsigned long region_size,
    unsigned long address,
    unsigned long length
);

int samp_state_bridge_signature_page_matches(
    unsigned long state,
    unsigned long type,
    unsigned long protection
);

int samp_state_bridge_state_page_matches(
    unsigned long state,
    unsigned long type,
    unsigned long protection
);

#endif
