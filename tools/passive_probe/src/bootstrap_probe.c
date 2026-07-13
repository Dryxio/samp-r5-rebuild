#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define PROBE_VERSION "1.0.0"
#define SAMP_WAIT_TIMEOUT_MS 30000
#define OBSERVATION_TIMEOUT_MS 60000
#define FINAL_STATE_SETTLE_MS 2000

#define RVA_MODE_D 0x0026DFE8
#define RVA_MODE_C 0x0026DFEC
#define RVA_VALUE_Z 0x0026DFF4
#define RVA_HOST 0x0026E0F5
#define RVA_PORT 0x0026E1F6
#define RVA_NICKNAME 0x0026E2F7
#define RVA_VALUE_L 0x0026E3F8
#define RVA_GTA_VARIANT 0x0026EB28
#define RVA_SECONDARY_ROOT 0x0026EBAC
#define RVA_POST_READY_FLAG 0x0014FDA4

#define GTA_STATE_ADDRESS 0x00C8D4C0
#define GTA_FLAG_READY_ADDRESS 0x00BA6831
#define GTA_FLAG_A_ADDRESS 0x00BA67A4
#define GTA_FLAG_B_ADDRESS 0x00BA677B

static FILE *g_log = NULL;
static LARGE_INTEGER g_frequency;
static LARGE_INTEGER g_start;

static double elapsed_ms(void)
{
    LARGE_INTEGER now;

    QueryPerformanceCounter(&now);
    if (g_frequency.QuadPart == 0) {
        return 0.0;
    }
    return ((double)(now.QuadPart - g_start.QuadPart) * 1000.0) /
        (double)g_frequency.QuadPart;
}

static void log_line(const char *format, ...)
{
    va_list arguments;

    if (g_log == NULL) {
        return;
    }

    fprintf(g_log, "t_ms=%.3f ", elapsed_ms());
    va_start(arguments, format);
    vfprintf(g_log, format, arguments);
    va_end(arguments);
    fputc('\n', g_log);
    fflush(g_log);
}

static int safe_read(const void *address, void *output, SIZE_T size)
{
    SIZE_T read_count;

    read_count = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), address, output, size, &read_count)) {
        return 0;
    }
    return read_count == size;
}

static int read_u32(const BYTE *base, DWORD rva, DWORD *value)
{
    return safe_read(base + rva, value, sizeof(*value));
}

static int read_absolute_u8(DWORD address, BYTE *value)
{
    return safe_read((const void *)(ULONG_PTR)address, value, sizeof(*value));
}

static int read_absolute_u32(DWORD address, DWORD *value)
{
    return safe_read((const void *)(ULONG_PTR)address, value, sizeof(*value));
}

static int read_bounded_string(const BYTE *base, DWORD rva, char *output, SIZE_T capacity)
{
    SIZE_T index;
    BYTE value;

    if (capacity == 0) {
        return 0;
    }

    for (index = 0; index + 1 < capacity; ++index) {
        if (!safe_read(base + rva + index, &value, 1)) {
            output[index] = '\0';
            return 0;
        }
        if (value == 0) {
            output[index] = '\0';
            return 1;
        }
        if (value < 0x20 || value > 0x7e) {
            output[index] = '?';
        }
        else {
            output[index] = (char)value;
        }
    }

    output[capacity - 1] = '\0';
    return 1;
}

static void log_launch_globals(const BYTE *samp_base)
{
    DWORD mode_d;
    DWORD mode_c;
    DWORD value_l;
    char value_z[257];
    char host[257];
    char port[257];
    char nickname[257];

    mode_d = 0xffffffff;
    mode_c = 0xffffffff;
    value_l = 0xffffffff;
    memset(value_z, 0, sizeof(value_z));
    memset(host, 0, sizeof(host));
    memset(port, 0, sizeof(port));
    memset(nickname, 0, sizeof(nickname));

    read_u32(samp_base, RVA_MODE_D, &mode_d);
    read_u32(samp_base, RVA_MODE_C, &mode_c);
    read_u32(samp_base, RVA_VALUE_L, &value_l);
    read_bounded_string(samp_base, RVA_VALUE_Z, value_z, sizeof(value_z));
    read_bounded_string(samp_base, RVA_HOST, host, sizeof(host));
    read_bounded_string(samp_base, RVA_PORT, port, sizeof(port));
    read_bounded_string(samp_base, RVA_NICKNAME, nickname, sizeof(nickname));

    log_line("launch.mode_d=%lu", mode_d);
    log_line("launch.mode_c=%lu", mode_c);
    log_line("launch.host=%s", host);
    log_line("launch.port=%s", port);
    log_line("launch.nickname=%s", nickname);
    log_line("launch.value_l=0x%08lX", value_l);
    log_line("launch.value_z=%s", value_z);
}

static DWORD WINAPI probe_worker(LPVOID parameter)
{
    char executable[MAX_PATH];
    char root[MAX_PATH];
    char trace_directory[MAX_PATH];
    char log_path[MAX_PATH];
    char samp_path[MAX_PATH];
    char *separator;
    BYTE *samp_base;
    DWORD waited;
    DWORD last_state;
    DWORD last_variant;
    DWORD last_root;
    DWORD last_post_ready;
    BYTE last_flag_ready;
    BYTE last_flag_a;
    BYTE last_flag_b;
    double final_state_since;

    (void)parameter;
    QueryPerformanceFrequency(&g_frequency);
    QueryPerformanceCounter(&g_start);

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
    _snprintf(log_path, sizeof(log_path) - 1, "%s\\samp-r5-bootstrap-probe.log", trace_directory);
    log_path[sizeof(log_path) - 1] = '\0';
    g_log = fopen(log_path, "w");
    if (g_log == NULL) {
        return 3;
    }

    log_line("=== samp-r5-bootstrap-probe begin ===");
    log_line("probe.version=%s", PROBE_VERSION);
    log_line("probe.behavior=read_only_no_hooks_no_process_memory_writes_no_network_interception");
    log_line("process.pid=%lu", GetCurrentProcessId());
    log_line("process.command_line=%s", GetCommandLineA());

    samp_base = NULL;
    waited = 0;
    while (waited <= SAMP_WAIT_TIMEOUT_MS) {
        samp_base = (BYTE *)GetModuleHandleA("samp.dll");
        if (samp_base != NULL) {
            break;
        }
        Sleep(1);
        waited += 1;
    }
    if (samp_base == NULL) {
        log_line("samp.status=not_loaded_before_timeout");
        log_line("=== samp-r5-bootstrap-probe end ===");
        fclose(g_log);
        g_log = NULL;
        return 4;
    }

    memset(samp_path, 0, sizeof(samp_path));
    GetModuleFileNameA((HMODULE)samp_base, samp_path, sizeof(samp_path) - 1);
    log_line("samp.status=loaded");
    log_line("samp.path=%s", samp_path);
    log_line("samp.base=0x%08lX", (DWORD)(ULONG_PTR)samp_base);
    log_launch_globals(samp_base);

    last_state = 0xffffffff;
    last_variant = 0xffffffff;
    last_root = 0xffffffff;
    last_post_ready = 0xffffffff;
    last_flag_ready = 0xff;
    last_flag_a = 0xff;
    last_flag_b = 0xff;
    final_state_since = -1.0;

    while (elapsed_ms() <= OBSERVATION_TIMEOUT_MS) {
        DWORD state;
        DWORD variant;
        DWORD root_pointer;
        DWORD post_ready;
        BYTE flag_ready;
        BYTE flag_a;
        BYTE flag_b;

        if (read_absolute_u32(GTA_STATE_ADDRESS, &state) && state != last_state) {
            log_line("gta.state=%lu", state);
            last_state = state;
            if (state == 8) {
                final_state_since = elapsed_ms();
            }
        }
        if (read_u32(samp_base, RVA_GTA_VARIANT, &variant) && variant != last_variant) {
            log_line("samp.gta_variant=%lu", variant);
            last_variant = variant;
        }
        if (read_u32(samp_base, RVA_SECONDARY_ROOT, &root_pointer) && root_pointer != last_root) {
            log_line("samp.secondary_root=0x%08lX", root_pointer);
            last_root = root_pointer;
        }
        if (read_u32(samp_base, RVA_POST_READY_FLAG, &post_ready) && post_ready != last_post_ready) {
            log_line("samp.post_ready=%lu", post_ready);
            last_post_ready = post_ready;
        }
        if (read_absolute_u8(GTA_FLAG_READY_ADDRESS, &flag_ready) && flag_ready != last_flag_ready) {
            log_line("gta.flag_ready=%u", flag_ready);
            last_flag_ready = flag_ready;
        }
        if (read_absolute_u8(GTA_FLAG_A_ADDRESS, &flag_a) && flag_a != last_flag_a) {
            log_line("gta.flag_a=%u", flag_a);
            last_flag_a = flag_a;
        }
        if (read_absolute_u8(GTA_FLAG_B_ADDRESS, &flag_b) && flag_b != last_flag_b) {
            log_line("gta.flag_b=%u", flag_b);
            last_flag_b = flag_b;
        }

        if (final_state_since >= 0.0 && elapsed_ms() - final_state_since >= FINAL_STATE_SETTLE_MS) {
            break;
        }
        Sleep(1);
    }

    log_line("observation.completed=1");
    log_line("observation.final_state=%lu", last_state);
    log_line("observation.final_variant=%lu", last_variant);
    log_line("=== samp-r5-bootstrap-probe end ===");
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
