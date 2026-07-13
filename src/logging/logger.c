#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "samp_rebuild/logger.h"

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static HANDLE g_log = INVALID_HANDLE_VALUE;

int samp_log_open(void *module_handle)
{
    char module_path[MAX_PATH];
    char log_path[MAX_PATH];
    char *separator;

    memset(module_path, 0, sizeof(module_path));
    if (GetModuleFileNameA((HMODULE)module_handle, module_path, sizeof(module_path) - 1) == 0) {
        return 0;
    }
    separator = strrchr(module_path, '\\');
    if (separator == NULL) {
        return 0;
    }
    *separator = '\0';

    _snprintf(log_path, sizeof(log_path) - 1, "%s\\samp-rebuild.log", module_path);
    log_path[sizeof(log_path) - 1] = '\0';
    g_log = CreateFileA(
        log_path,
        GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (g_log == INVALID_HANDLE_VALUE) {
        return 0;
    }
    SetFilePointer(g_log, 0, NULL, FILE_END);
    return 1;
}

void samp_log_write(const char *format, ...)
{
    SYSTEMTIME now;
    char message[1024];
    char line[1200];
    va_list arguments;
    int message_length;
    int line_length;
    DWORD written;

    if (g_log == INVALID_HANDLE_VALUE) {
        return;
    }

    va_start(arguments, format);
    message_length = _vsnprintf(message, sizeof(message) - 1, format, arguments);
    va_end(arguments);
    if (message_length < 0 || message_length >= (int)sizeof(message)) {
        message[sizeof(message) - 1] = '\0';
    }

    GetSystemTime(&now);
    line_length = _snprintf(
        line,
        sizeof(line) - 1,
        "%04u-%02u-%02uT%02u:%02u:%02u.%03uZ %s\r\n",
        now.wYear,
        now.wMonth,
        now.wDay,
        now.wHour,
        now.wMinute,
        now.wSecond,
        now.wMilliseconds,
        message
    );
    if (line_length < 0 || line_length >= (int)sizeof(line)) {
        line[sizeof(line) - 1] = '\0';
        line_length = (int)strlen(line);
    }
    written = 0;
    WriteFile(g_log, line, (DWORD)line_length, &written, NULL);
    FlushFileBuffers(g_log);
}

void samp_log_close(void)
{
    if (g_log != INVALID_HANDLE_VALUE) {
        CloseHandle(g_log);
        g_log = INVALID_HANDLE_VALUE;
    }
}
