#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#ifndef TH32CS_SNAPMODULE32
#define TH32CS_SNAPMODULE32 0x00000010
#endif

#define PROBE_VERSION "1.0.0"
#define SAMP_WAIT_TIMEOUT_MS 30000
#define SAMP_WAIT_INTERVAL_MS 50

static FILE *g_log = NULL;

static void log_line(const char *format, ...)
{
    va_list arguments;

    if (g_log == NULL) {
        return;
    }

    va_start(arguments, format);
    vfprintf(g_log, format, arguments);
    va_end(arguments);
    fputc('\n', g_log);
    fflush(g_log);
}

static void log_utc_time(void)
{
    SYSTEMTIME value;

    GetSystemTime(&value);
    log_line(
        "utc=%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",
        value.wYear,
        value.wMonth,
        value.wDay,
        value.wHour,
        value.wMinute,
        value.wSecond,
        value.wMilliseconds
    );
}

static void log_samp_pe(HMODULE module)
{
    BYTE *base;
    IMAGE_DOS_HEADER *dos;
    IMAGE_NT_HEADERS32 *nt;
    IMAGE_SECTION_HEADER *section;
    WORD index;

    base = (BYTE *)module;
    dos = (IMAGE_DOS_HEADER *)base;

    if (dos->e_magic != IMAGE_DOS_SIGNATURE ||
        dos->e_lfanew <= 0 ||
        dos->e_lfanew > 0x100000) {
        log_line("samp.pe_status=invalid_dos_header");
        return;
    }

    nt = (IMAGE_NT_HEADERS32 *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        log_line("samp.pe_status=invalid_nt_header");
        return;
    }

    log_line("samp.pe_status=valid");
    log_line("samp.machine=0x%04X", nt->FileHeader.Machine);
    log_line("samp.timestamp=0x%08lX", nt->FileHeader.TimeDateStamp);
    log_line("samp.section_count=%u", nt->FileHeader.NumberOfSections);
    log_line("samp.characteristics=0x%04X", nt->FileHeader.Characteristics);
    log_line("samp.entry_rva=0x%08lX", nt->OptionalHeader.AddressOfEntryPoint);
    log_line("samp.preferred_image_base=0x%08lX", nt->OptionalHeader.ImageBase);
    log_line("samp.loaded_image_base=0x%08lX", (DWORD)(ULONG_PTR)module);
    log_line("samp.image_size=0x%08lX", nt->OptionalHeader.SizeOfImage);
    log_line("samp.headers_size=0x%08lX", nt->OptionalHeader.SizeOfHeaders);
    log_line("samp.checksum=0x%08lX", nt->OptionalHeader.CheckSum);

    section = IMAGE_FIRST_SECTION(nt);
    for (index = 0; index < nt->FileHeader.NumberOfSections && index < 96; ++index) {
        char name[IMAGE_SIZEOF_SHORT_NAME + 1];

        memset(name, 0, sizeof(name));
        memcpy(name, section[index].Name, IMAGE_SIZEOF_SHORT_NAME);
        log_line(
            "samp.section[%u]=name:%s rva:0x%08lX virtual_size:0x%08lX raw_size:0x%08lX flags:0x%08lX",
            index,
            name,
            section[index].VirtualAddress,
            section[index].Misc.VirtualSize,
            section[index].SizeOfRawData,
            section[index].Characteristics
        );
    }
}

static void log_modules(void)
{
    HANDLE snapshot;
    MODULEENTRY32 module;

    snapshot = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
        GetCurrentProcessId()
    );
    if (snapshot == INVALID_HANDLE_VALUE) {
        log_line("modules.status=snapshot_failed win32_error=%lu", GetLastError());
        return;
    }

    memset(&module, 0, sizeof(module));
    module.dwSize = sizeof(module);
    if (!Module32First(snapshot, &module)) {
        log_line("modules.status=enumeration_failed win32_error=%lu", GetLastError());
        CloseHandle(snapshot);
        return;
    }

    log_line("modules.begin");
    do {
        log_line(
            "module=name:%s base:0x%08lX size:0x%08lX path:%s",
            module.szModule,
            (DWORD)(ULONG_PTR)module.modBaseAddr,
            module.modBaseSize,
            module.szExePath
        );
    } while (Module32Next(snapshot, &module));
    log_line("modules.end");

    CloseHandle(snapshot);
}

static DWORD WINAPI probe_worker(LPVOID parameter)
{
    char executable[MAX_PATH];
    char root[MAX_PATH];
    char trace_directory[MAX_PATH];
    char log_path[MAX_PATH];
    char *separator;
    HMODULE samp_module;
    DWORD waited;

    (void)parameter;
    memset(executable, 0, sizeof(executable));
    if (GetModuleFileNameA(NULL, executable, sizeof(executable) - 1) == 0) {
        return 1;
    }

    strcpy(root, executable);
    separator = strrchr(root, '\\');
    if (separator == NULL) {
        return 2;
    }
    *separator = '\0';

    _snprintf(trace_directory, sizeof(trace_directory) - 1, "%s\\trace", root);
    trace_directory[sizeof(trace_directory) - 1] = '\0';
    CreateDirectoryA(trace_directory, NULL);

    _snprintf(log_path, sizeof(log_path) - 1, "%s\\samp-r5-passive-probe.log", trace_directory);
    log_path[sizeof(log_path) - 1] = '\0';
    g_log = fopen(log_path, "a");
    if (g_log == NULL) {
        return 3;
    }

    log_line("=== samp-r5-passive-probe begin ===");
    log_line("probe.version=%s", PROBE_VERSION);
    log_line("probe.behavior=passive_no_hooks_no_memory_writes_no_network_interception");
    log_utc_time();
    log_line("process.pid=%lu", GetCurrentProcessId());
    log_line("process.executable=%s", executable);
    log_line("process.command_line=%s", GetCommandLineA());

    samp_module = NULL;
    waited = 0;
    while (waited <= SAMP_WAIT_TIMEOUT_MS) {
        samp_module = GetModuleHandleA("samp.dll");
        if (samp_module != NULL) {
            break;
        }
        Sleep(SAMP_WAIT_INTERVAL_MS);
        waited += SAMP_WAIT_INTERVAL_MS;
    }

    log_line("samp.waited_ms=%lu", waited);
    if (samp_module == NULL) {
        log_line("samp.status=not_loaded_before_timeout");
    }
    else {
        char samp_path[MAX_PATH];

        memset(samp_path, 0, sizeof(samp_path));
        GetModuleFileNameA(samp_module, samp_path, sizeof(samp_path) - 1);
        log_line("samp.status=loaded");
        log_line("samp.path=%s", samp_path);
        log_samp_pe(samp_module);
    }

    log_modules();
    log_line("=== samp-r5-passive-probe end ===");
    fclose(g_log);
    g_log = NULL;
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    HANDLE thread;

    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) {
        return TRUE;
    }

    DisableThreadLibraryCalls(instance);
    thread = CreateThread(NULL, 0, probe_worker, NULL, 0, NULL);
    if (thread != NULL) {
        CloseHandle(thread);
    }
    return TRUE;
}
