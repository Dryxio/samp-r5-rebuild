#ifndef SAMP_REBUILD_RUNTIME_H
#define SAMP_REBUILD_RUNTIME_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

DWORD WINAPI samp_runtime_worker(LPVOID parameter);
void samp_runtime_request_stop(void);

#endif
