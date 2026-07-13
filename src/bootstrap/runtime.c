#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "samp_rebuild/launch_options.h"
#include "samp_rebuild/file_identity.h"
#include "samp_rebuild/gta_observer.h"
#include "samp_rebuild/gta_state_bridge.h"
#include "samp_rebuild/logger.h"
#include "samp_rebuild/runtime.h"
#include "samp_rebuild/state_bridge.h"
#include "samp_rebuild/version.h"

#include <string.h>

#define EXPECTED_GTA_SHA256 "a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26"
#define EXPECTED_GTA_SIZE_LOW 14383616UL
#define EXPECTED_GTA_SIZE_HIGH 0UL
#define GTA_OBSERVATION_MS 15000

static volatile LONG g_stop_requested = 0;

void samp_runtime_request_stop(void)
{
    InterlockedExchange((LONG *)&g_stop_requested, 1);
}

static int inspect_host_executable(unsigned long file_size_low, unsigned long file_size_high)
{
    BYTE *base;
    IMAGE_DOS_HEADER *dos;
    IMAGE_NT_HEADERS32 *nt;

    base = (BYTE *)GetModuleHandleA(NULL);
    if (base == NULL) {
        samp_log_write("host.status=missing_module");
        samp_log_write("bridge.guard.host_module=fail");
        return 0;
    }
    samp_log_write("bridge.guard.host_module=pass");
    dos = (IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x100000) {
        samp_log_write("host.status=invalid_dos_header");
        samp_log_write("bridge.guard.host_dos=fail");
        return 0;
    }
    samp_log_write("bridge.guard.host_dos=pass");
    nt = (IMAGE_NT_HEADERS32 *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        samp_log_write("host.status=invalid_nt_signature");
        samp_log_write("bridge.guard.host_nt=fail");
        return 0;
    }
    samp_log_write("bridge.guard.host_nt=pass");
    if (!samp_state_bridge_host_matches(
            file_size_low,
            file_size_high,
            (DWORD)(ULONG_PTR)base,
            nt->OptionalHeader.SizeOfImage,
            nt->OptionalHeader.Magic,
            nt->FileHeader.Machine)) {
        samp_log_write("host.status=invalid_pe32_x86");
        samp_log_write("bridge.guard.host_identity=fail");
        return 0;
    }

    samp_log_write("host.status=pe32_x86");
    samp_log_write("host.image_base=0x%08lX", (DWORD)(ULONG_PTR)base);
    samp_log_write("host.timestamp=0x%08lX", nt->FileHeader.TimeDateStamp);
    samp_log_write("host.entry_rva=0x%08lX", nt->OptionalHeader.AddressOfEntryPoint);
    samp_log_write("host.image_size=0x%08lX", nt->OptionalHeader.SizeOfImage);
    samp_log_write("host.optional_magic=0x%04X", nt->OptionalHeader.Magic);
    samp_log_write("host.machine=0x%04X", nt->FileHeader.Machine);
    samp_log_write("bridge.guard.host_identity=pass");
    return 1;
}

DWORD WINAPI samp_runtime_worker(LPVOID parameter)
{
    SampLaunchOptions options;
    char parse_error[256];
    char executable[MAX_PATH];
    char gta_hash[65];
    unsigned long gta_size_low;
    unsigned long gta_size_high;
    HMODULE module;

    module = (HMODULE)parameter;
    if (!samp_log_open(module)) {
        return 1;
    }

    samp_log_write("=== samp-r5-rebuild candidate begin ===");
    samp_log_write("candidate.version=%s", SAMP_REBUILD_VERSION);
    samp_log_write("candidate.target=%s", SAMP_REBUILD_TARGET);
    samp_log_write("candidate.behavior=one_gta_state_cas_no_hooks_no_virtualprotect_no_network");
    samp_log_write("candidate.phase=worker_started");
    samp_log_write("process.pid=%lu", GetCurrentProcessId());
    samp_log_write("process.command_line=%s", GetCommandLineA());

    memset(&options, 0, sizeof(options));
    memset(parse_error, 0, sizeof(parse_error));
    if (!samp_launch_options_parse(GetCommandLineA(), &options, parse_error, sizeof(parse_error))) {
        samp_log_write("launch.status=invalid");
        samp_log_write("launch.error=%s", parse_error);
        samp_log_write("candidate.phase=failed_launch_parse");
        samp_log_write("=== samp-r5-rebuild candidate end ===");
        samp_log_close();
        return 2;
    }

    samp_log_write("launch.status=valid");
    samp_log_write("launch.mode_c=%d", options.mode_c);
    samp_log_write("launch.mode_d=%d", options.mode_d);
    samp_log_write("launch.host=%s", options.host);
    samp_log_write("launch.port=%s", options.port);
    samp_log_write("launch.nickname=%s", options.nickname);
    samp_log_write("launch.value_l_present=%d", options.has_value_l);
    samp_log_write("launch.value_l=%lu", options.value_l);
    samp_log_write("launch.value_z_present=%d", options.has_value_z);
    samp_log_write("launch.unknown_switches=%u", options.unknown_switches);
    samp_log_write("candidate.phase=command_parsed");

    memset(executable, 0, sizeof(executable));
    memset(gta_hash, 0, sizeof(gta_hash));
    gta_size_low = 0;
    gta_size_high = 0;
    if (GetModuleFileNameA(NULL, executable, sizeof(executable) - 1) == 0 ||
        !samp_file_sha256(executable, gta_hash, sizeof(gta_hash), &gta_size_low, &gta_size_high)) {
        samp_log_write("gta.identity_status=hash_failed");
        samp_log_write("candidate.phase=failed_gta_identity");
        samp_log_write("=== samp-r5-rebuild candidate end ===");
        samp_log_close();
        return 3;
    }
    samp_log_write("gta.path=%s", executable);
    samp_log_write("gta.file_size_high=%lu", gta_size_high);
    samp_log_write("gta.file_size_low=%lu", gta_size_low);
    samp_log_write("gta.sha256=%s", gta_hash);
    if (gta_size_high != EXPECTED_GTA_SIZE_HIGH || gta_size_low != EXPECTED_GTA_SIZE_LOW) {
        samp_log_write("bridge.guard.gta_file_size=fail");
        samp_log_write("gta.identity_status=mismatch");
        samp_log_write("candidate.phase=failed_gta_identity");
        samp_log_write("=== samp-r5-rebuild candidate end ===");
        samp_log_close();
        return 4;
    }
    samp_log_write("bridge.guard.gta_file_size=pass");
    if (strcmp(gta_hash, EXPECTED_GTA_SHA256) != 0) {
        samp_log_write("bridge.guard.gta_sha256=fail");
        samp_log_write("gta.identity_status=mismatch");
        samp_log_write("candidate.phase=failed_gta_identity");
        samp_log_write("=== samp-r5-rebuild candidate end ===");
        samp_log_close();
        return 5;
    }
    samp_log_write("bridge.guard.gta_sha256=pass");
    samp_log_write("gta.identity_status=verified");
    samp_log_write("candidate.phase=gta_identity_verified");

    if (!inspect_host_executable(gta_size_low, gta_size_high)) {
        samp_log_write("candidate.phase=failed_host_validation");
        samp_log_write("=== samp-r5-rebuild candidate end ===");
        samp_log_close();
        return 6;
    }

    if (!samp_gta_state_bridge_run(GTA_OBSERVATION_MS, &g_stop_requested)) {
        samp_log_write("candidate.phase=failed_state_bridge");
        samp_log_write("=== samp-r5-rebuild candidate end ===");
        samp_log_close();
        return 7;
    }

    samp_log_write("candidate.phase=safe_stub_ready");
    samp_log_write("candidate.next=analyze_gta_state_6_to_7_contract");
    samp_log_write("=== samp-r5-rebuild candidate end ===");
    samp_log_close();
    return 0;
}
