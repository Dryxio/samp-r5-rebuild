#include "samp_rebuild/state_bridge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_signature(void)
{
    unsigned char signature[SAMP_STATE_BRIDGE_SIGNATURE_LENGTH];
    size_t index;

    memcpy(signature, samp_state_bridge_expected_signature(), sizeof(signature));
    assert(samp_state_bridge_signature_matches(signature, sizeof(signature)));
    assert(!samp_state_bridge_signature_matches(NULL, sizeof(signature)));
    assert(!samp_state_bridge_signature_matches(signature, sizeof(signature) - 1));

    for (index = 0; index < sizeof(signature); ++index) {
        signature[index] ^= 0x01;
        assert(!samp_state_bridge_signature_matches(signature, sizeof(signature)));
        signature[index] ^= 0x01;
    }
}

static void test_host_identity(void)
{
    assert(samp_state_bridge_host_matches(
        14383616UL, 0UL, 0x00400000UL, 0x01177000UL, 0x010bU, 0x014cU));
    assert(!samp_state_bridge_host_matches(
        14383615UL, 0UL, 0x00400000UL, 0x01177000UL, 0x010bU, 0x014cU));
    assert(!samp_state_bridge_host_matches(
        14383616UL, 1UL, 0x00400000UL, 0x01177000UL, 0x010bU, 0x014cU));
    assert(!samp_state_bridge_host_matches(
        14383616UL, 0UL, 0x00500000UL, 0x01177000UL, 0x010bU, 0x014cU));
    assert(!samp_state_bridge_host_matches(
        14383616UL, 0UL, 0x00400000UL, 0x01176000UL, 0x010bU, 0x014cU));
    assert(!samp_state_bridge_host_matches(
        14383616UL, 0UL, 0x00400000UL, 0x01177000UL, 0x020bU, 0x014cU));
    assert(!samp_state_bridge_host_matches(
        14383616UL, 0UL, 0x00400000UL, 0x01177000UL, 0x010bU, 0x8664U));
}

static void test_regions_and_pages(void)
{
    assert(samp_state_bridge_region_contains(0x747000UL, 0x1000UL, 0x747483UL, 30UL));
    assert(!samp_state_bridge_region_contains(0x748000UL, 0x1000UL, 0x747483UL, 30UL));
    assert(!samp_state_bridge_region_contains(0x747000UL, 0x490UL, 0x747483UL, 30UL));
    assert(!samp_state_bridge_region_contains(0xfffffff0UL, 0x10UL, 0xfffffff8UL, 16UL));

    assert(samp_state_bridge_signature_page_matches(0x1000UL, 0x1000000UL, 0x20UL));
    assert(samp_state_bridge_signature_page_matches(0x1000UL, 0x1000000UL, 0x220UL));
    assert(samp_state_bridge_signature_page_matches(0x1000UL, 0x1000000UL, 0x420UL));
    assert(!samp_state_bridge_signature_page_matches(0x1000UL, 0x1000000UL, 0x40UL));
    assert(!samp_state_bridge_signature_page_matches(0x1000UL, 0x1000000UL, 0x80UL));
    assert(!samp_state_bridge_signature_page_matches(0x1000UL, 0x1000000UL, 0x10UL));
    assert(!samp_state_bridge_signature_page_matches(0x1000UL, 0x1000000UL, 0x120UL));
    assert(!samp_state_bridge_signature_page_matches(0x1000UL, 0x1000000UL, 0x01UL));
    assert(!samp_state_bridge_signature_page_matches(0x2000UL, 0x1000000UL, 0x20UL));
    assert(!samp_state_bridge_signature_page_matches(0x1000UL, 0x20000UL, 0x20UL));

    assert(samp_state_bridge_state_page_matches(0x1000UL, 0x1000000UL, 0x04UL));
    assert(!samp_state_bridge_state_page_matches(0x1000UL, 0x1000000UL, 0x104UL));
    assert(!samp_state_bridge_state_page_matches(0x1000UL, 0x1000000UL, 0x02UL));
    assert(!samp_state_bridge_state_page_matches(0x2000UL, 0x1000000UL, 0x04UL));
    assert(!samp_state_bridge_state_page_matches(0x1000UL, 0x20000UL, 0x04UL));
}

int main(void)
{
    test_signature();
    test_host_identity();
    test_regions_and_pages();
    puts("state_bridge: PASS");
    return 0;
}
