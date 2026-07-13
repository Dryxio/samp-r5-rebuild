#ifndef SAMP_REBUILD_GTA_OBSERVER_H
#define SAMP_REBUILD_GTA_OBSERVER_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

int samp_gta_observer_run(DWORD timeout_ms, volatile LONG *stop_requested);

#endif
