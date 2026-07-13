#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "samp_rebuild/gta_observer.h"
#include "samp_rebuild/logger.h"

#define GTA_STATE_ADDRESS 0x00C8D4C0
#define GTA_FLAG_READY_ADDRESS 0x00BA6831
#define GTA_FLAG_A_ADDRESS 0x00BA67A4
#define GTA_FLAG_B_ADDRESS 0x00BA677B

static int read_process_value(DWORD address, void *output, SIZE_T size)
{
    SIZE_T read_count;

    read_count = 0;
    if (!ReadProcessMemory(
            GetCurrentProcess(),
            (const void *)(ULONG_PTR)address,
            output,
            size,
            &read_count)) {
        return 0;
    }
    return read_count == size;
}

int samp_gta_observer_run(DWORD timeout_ms, volatile LONG *stop_requested)
{
    DWORD started;
    DWORD elapsed;
    DWORD state;
    DWORD final_state;
    DWORD last_state;
    BYTE flag_ready;
    BYTE flag_a;
    BYTE flag_b;
    BYTE last_flag_ready;
    BYTE last_flag_a;
    BYTE last_flag_b;
    unsigned int state_changes;

    started = GetTickCount();
    final_state = 0xffffffff;
    last_state = 0xffffffff;
    last_flag_ready = 0xff;
    last_flag_a = 0xff;
    last_flag_b = 0xff;
    state_changes = 0;
    samp_log_write("candidate.phase=gta_observer_started");
    samp_log_write("observer.behavior=read_process_memory_only");
    samp_log_write("observer.sampling=yield_only_first_5000ms_then_1ms_sleep");

    do {
        if (stop_requested != NULL && InterlockedCompareExchange((LONG *)stop_requested, 0, 0) != 0) {
            samp_log_write("observer.stop_requested=1");
            break;
        }
        if (read_process_value(GTA_STATE_ADDRESS, &state, sizeof(state))) {
            final_state = state;
            if (state != last_state) {
                samp_log_write("gta.state=%lu", state);
                last_state = state;
                ++state_changes;
            }
        }
        if (read_process_value(GTA_FLAG_READY_ADDRESS, &flag_ready, sizeof(flag_ready)) &&
            flag_ready != last_flag_ready) {
            samp_log_write("gta.flag_ready=%u", flag_ready);
            last_flag_ready = flag_ready;
        }
        if (read_process_value(GTA_FLAG_A_ADDRESS, &flag_a, sizeof(flag_a)) && flag_a != last_flag_a) {
            samp_log_write("gta.flag_a=%u", flag_a);
            last_flag_a = flag_a;
        }
        if (read_process_value(GTA_FLAG_B_ADDRESS, &flag_b, sizeof(flag_b)) && flag_b != last_flag_b) {
            samp_log_write("gta.flag_b=%u", flag_b);
            last_flag_b = flag_b;
        }
        elapsed = GetTickCount() - started;
        if (elapsed < 5000) {
            Sleep(0);
        } else {
            Sleep(1);
        }
    } while (elapsed < timeout_ms);

    samp_log_write("observer.completed=1");
    samp_log_write("observer.elapsed_ms=%lu", GetTickCount() - started);
    samp_log_write("observer.state_changes=%u", state_changes);
    samp_log_write("observer.final_state=%lu", final_state);
    samp_log_write("candidate.phase=gta_observer_complete");
    return state_changes != 0;
}
