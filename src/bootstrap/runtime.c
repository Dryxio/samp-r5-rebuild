#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "samp_rebuild/launch_options.h"
#include "samp_rebuild/logger.h"
#include "samp_rebuild/runtime.h"
#include "samp_rebuild/version.h"

#include <string.h>

static int inspect_host_executable(void)
{
    BYTE *base;
    IMAGE_DOS_HEADER *dos;
    IMAGE_NT_HEADERS32 *nt;

    base = (BYTE *)GetModuleHandleA(NULL);
    if (base == NULL) {
        samp_log_write("host.status=missing_module");
        return 0;
    }
    dos = (IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x100000) {
        samp_log_write("host.status=invalid_dos_header");
        return 0;
    }
    nt = (IMAGE_NT_HEADERS32 *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386) {
        samp_log_write("host.status=invalid_pe32_x86");
        return 0;
    }

    samp_log_write("host.status=pe32_x86");
    samp_log_write("host.image_base=0x%08lX", (DWORD)(ULONG_PTR)base);
    samp_log_write("host.timestamp=0x%08lX", nt->FileHeader.TimeDateStamp);
    samp_log_write("host.entry_rva=0x%08lX", nt->OptionalHeader.AddressOfEntryPoint);
    samp_log_write("host.image_size=0x%08lX", nt->OptionalHeader.SizeOfImage);
    return 1;
}

DWORD WINAPI samp_runtime_worker(LPVOID parameter)
{
    SampLaunchOptions options;
    char parse_error[256];
    HMODULE module;

    module = (HMODULE)parameter;
    if (!samp_log_open(module)) {
        return 1;
    }

    samp_log_write("=== samp-r5-rebuild candidate begin ===");
    samp_log_write("candidate.version=%s", SAMP_REBUILD_VERSION);
    samp_log_write("candidate.target=%s", SAMP_REBUILD_TARGET);
    samp_log_write("candidate.behavior=no_hooks_no_gta_memory_writes_no_network");
    samp_log_write("candidate.phase=worker_started");
    samp_log_write("process.pid=%lu", GetCurrentProcessId());
    samp_log_write("process.command_line=%s", GetCommandLineA());

    if (!inspect_host_executable()) {
        samp_log_write("candidate.phase=failed_host_validation");
        samp_log_write("=== samp-r5-rebuild candidate end ===");
        samp_log_close();
        return 2;
    }

    memset(&options, 0, sizeof(options));
    memset(parse_error, 0, sizeof(parse_error));
    if (!samp_launch_options_parse(GetCommandLineA(), &options, parse_error, sizeof(parse_error))) {
        samp_log_write("launch.status=invalid");
        samp_log_write("launch.error=%s", parse_error);
        samp_log_write("candidate.phase=failed_launch_parse");
        samp_log_write("=== samp-r5-rebuild candidate end ===");
        samp_log_close();
        return 3;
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

    samp_log_write("candidate.phase=safe_stub_ready");
    samp_log_write("candidate.next=wait_for_first_version_gated_gta_integration");
    samp_log_write("=== samp-r5-rebuild candidate end ===");
    samp_log_close();
    return 0;
}
