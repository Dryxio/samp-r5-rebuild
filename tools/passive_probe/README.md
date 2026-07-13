# Passive original-client probe

`samp-r5-passive-probe.asi` records only process and PE metadata from an
original-client run. Version 1.0.0 does not install hooks, modify process
memory, or inspect network traffic.

The output is appended to `trace\samp-r5-passive-probe.log` in the trace game
installation. The probe waits up to 30 seconds for `samp.dll`, records its PE
identity and section table, then snapshots the loaded module list.

Build and deployment are performed by
`tools/windows/install_trace_environment.ps1`. The script deliberately builds
inside the Windows VM, using its x86 Visual C++ 2003 compiler, so the resulting
ASI is a 32-bit DLL compatible with GTA: San Andreas 1.0 US.

`bootstrap_probe.c` is the second, still read-only probe. It samples the
evidence-backed launch globals, GTA variant, and GTA bootstrap state transitions
without hooks or writes. It is deployed separately by
`tools/windows/install_bootstrap_probe.ps1` so only one probe is active per run.
