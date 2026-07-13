#ifndef SAMP_REBUILD_GTA_STATE_BRIDGE_H
#define SAMP_REBUILD_GTA_STATE_BRIDGE_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

int samp_gta_state_bridge_run(DWORD observation_ms, volatile LONG *stop_requested);

#endif
