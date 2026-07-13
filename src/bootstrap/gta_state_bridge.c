#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "samp_rebuild/gta_observer.h"
#include "samp_rebuild/gta_state_bridge.h"
#include "samp_rebuild/logger.h"
#include "samp_rebuild/state_bridge.h"

#include <string.h>

#define GTA_SIGNATURE_ADDRESS 0x00747483UL
#define GTA_STATE_ADDRESS 0x00C8D4C0UL

static void signature_to_hex(const unsigned char *signature, char *output, size_t capacity)
{
    static const char digits[] = "0123456789abcdef";
    size_t index;

    if (capacity < (SAMP_STATE_BRIDGE_SIGNATURE_LENGTH * 2U) + 1U) {
        if (capacity != 0) {
            output[0] = '\0';
        }
        return;
    }
    for (index = 0; index < SAMP_STATE_BRIDGE_SIGNATURE_LENGTH; ++index) {
        output[index * 2U] = digits[signature[index] >> 4];
        output[(index * 2U) + 1U] = digits[signature[index] & 0x0f];
    }
    output[SAMP_STATE_BRIDGE_SIGNATURE_LENGTH * 2U] = '\0';
}

static int query_region(DWORD address, MEMORY_BASIC_INFORMATION *information)
{
    SIZE_T result;

    memset(information, 0, sizeof(*information));
    result = VirtualQuery((const void *)(ULONG_PTR)address, information, sizeof(*information));
    return result == sizeof(*information);
}

int samp_gta_state_bridge_run(DWORD observation_ms, volatile LONG *stop_requested)
{
    MEMORY_BASIC_INFORMATION signature_page;
    MEMORY_BASIC_INFORMATION state_page;
    unsigned char signature_before[SAMP_STATE_BRIDGE_SIGNATURE_LENGTH];
    unsigned char signature_after[SAMP_STATE_BRIDGE_SIGNATURE_LENGTH];
    char signature_before_hex[(SAMP_STATE_BRIDGE_SIGNATURE_LENGTH * 2) + 1];
    char signature_after_hex[(SAMP_STATE_BRIDGE_SIGNATURE_LENGTH * 2) + 1];
    volatile LONG *state_address;
    LONG state_before;
    LONG cas_previous;
    LONG state_after;

    samp_log_write("candidate.phase=state_bridge_guarding");
    samp_log_write("bridge.behavior=one_atomic_state_write_no_hooks_no_virtualprotect_no_network");

    if (!query_region(GTA_SIGNATURE_ADDRESS, &signature_page)) {
        samp_log_write("bridge.guard.signature_virtual_query=fail error=%lu", GetLastError());
        return 0;
    }
    samp_log_write("bridge.signature_page.base=0x%08lX", (DWORD)(ULONG_PTR)signature_page.BaseAddress);
    samp_log_write("bridge.signature_page.size=0x%08lX", (DWORD)signature_page.RegionSize);
    samp_log_write("bridge.signature_page.state=0x%08lX", signature_page.State);
    samp_log_write("bridge.signature_page.type=0x%08lX", signature_page.Type);
    samp_log_write("bridge.signature_page.protect=0x%08lX", signature_page.Protect);
    if (!samp_state_bridge_signature_page_matches(
            signature_page.State,
            signature_page.Type,
            signature_page.Protect)) {
        samp_log_write("bridge.guard.signature_page=fail");
        return 0;
    }
    if (!samp_state_bridge_region_contains(
            (DWORD)(ULONG_PTR)signature_page.BaseAddress,
            (DWORD)signature_page.RegionSize,
            GTA_SIGNATURE_ADDRESS,
            SAMP_STATE_BRIDGE_SIGNATURE_LENGTH)) {
        samp_log_write("bridge.guard.signature_region=fail");
        return 0;
    }
    samp_log_write("bridge.guard.signature_virtual_query=pass");
    samp_log_write("bridge.guard.signature_page=pass");
    samp_log_write("bridge.guard.signature_region=pass");

    memcpy(signature_before, (const void *)(ULONG_PTR)GTA_SIGNATURE_ADDRESS, sizeof(signature_before));
    signature_to_hex(signature_before, signature_before_hex, sizeof(signature_before_hex));
    samp_log_write("bridge.signature.before=%s", signature_before_hex);
    if (!samp_state_bridge_signature_matches(signature_before, sizeof(signature_before))) {
        samp_log_write("bridge.guard.signature_bytes=fail");
        return 0;
    }
    samp_log_write("bridge.guard.signature_bytes=pass");

    if (!query_region(GTA_STATE_ADDRESS, &state_page)) {
        samp_log_write("bridge.guard.state_virtual_query=fail error=%lu", GetLastError());
        return 0;
    }
    samp_log_write("bridge.state_page.base=0x%08lX", (DWORD)(ULONG_PTR)state_page.BaseAddress);
    samp_log_write("bridge.state_page.size=0x%08lX", (DWORD)state_page.RegionSize);
    samp_log_write("bridge.state_page.state=0x%08lX", state_page.State);
    samp_log_write("bridge.state_page.type=0x%08lX", state_page.Type);
    samp_log_write("bridge.state_page.protect=0x%08lX", state_page.Protect);
    if (!samp_state_bridge_state_page_matches(state_page.State, state_page.Type, state_page.Protect)) {
        samp_log_write("bridge.guard.state_page=fail");
        return 0;
    }
    if (!samp_state_bridge_region_contains(
            (DWORD)(ULONG_PTR)state_page.BaseAddress,
            (DWORD)state_page.RegionSize,
            GTA_STATE_ADDRESS,
            sizeof(LONG))) {
        samp_log_write("bridge.guard.state_region=fail");
        return 0;
    }
    samp_log_write("bridge.guard.state_virtual_query=pass");
    samp_log_write("bridge.guard.state_page=pass");
    samp_log_write("bridge.guard.state_region=pass");

    state_address = (volatile LONG *)(ULONG_PTR)GTA_STATE_ADDRESS;
    state_before = *state_address;
    samp_log_write("bridge.state.before=%ld", state_before);
    if (state_before != 0) {
        samp_log_write("bridge.guard.initial_state_zero=fail");
        return 0;
    }
    samp_log_write("bridge.guard.initial_state_zero=pass");

    cas_previous = InterlockedCompareExchange((LONG *)state_address, 5, 0);
    samp_log_write("bridge.cas.count=1");
    samp_log_write("bridge.cas.expected=0");
    samp_log_write("bridge.cas.desired=5");
    samp_log_write("bridge.cas.previous=%ld", cas_previous);
    samp_log_write("bridge.cas.success=%d", cas_previous == 0);
    if (cas_previous != 0) {
        samp_log_write("bridge.guard.cas_nominal=fail");
        return 0;
    }
    samp_log_write("bridge.guard.cas_nominal=pass");
    state_after = *state_address;
    samp_log_write("bridge.state.after_cas=%ld", state_after);

    memcpy(signature_after, (const void *)(ULONG_PTR)GTA_SIGNATURE_ADDRESS, sizeof(signature_after));
    signature_to_hex(signature_after, signature_after_hex, sizeof(signature_after_hex));
    samp_log_write("bridge.signature.after=%s", signature_after_hex);
    if (!samp_state_bridge_signature_matches(signature_after, sizeof(signature_after)) ||
        memcmp(signature_before, signature_after, sizeof(signature_before)) != 0) {
        samp_log_write("bridge.guard.signature_after=fail");
        return 0;
    }
    samp_log_write("bridge.guard.signature_after=pass");
    samp_log_write("candidate.phase=state_bridge_complete");

    return samp_gta_observer_run(observation_ms, stop_requested);
}
