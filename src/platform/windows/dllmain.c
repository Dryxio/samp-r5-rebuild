#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "samp_rebuild/runtime.h"

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    HANDLE worker;

    (void)reserved;
    if (reason == DLL_PROCESS_DETACH) {
        samp_runtime_request_stop();
        return TRUE;
    }
    if (reason != DLL_PROCESS_ATTACH) {
        return TRUE;
    }

    DisableThreadLibraryCalls(instance);
    worker = CreateThread(NULL, 0, samp_runtime_worker, instance, 0, NULL);
    if (worker == NULL) {
        return FALSE;
    }
    CloseHandle(worker);
    return TRUE;
}
