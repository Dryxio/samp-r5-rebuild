# Scenario 002: original R5 passive-load probe

## Purpose

Prove that a newly built x86 ASI can load beside the frozen original R5 client
and collect basic process/PE metadata without hooking functions, changing game
memory, or intercepting network traffic.

## Environment

- Trace installation: `C:\dev\SAMP-TRACE`
- Trace seed manifest: `C:\dev\samp-r5-trace-baseline\game-files-sha256.csv`
- Seed comparison: `433` files, `0` path/length/SHA-256 differences from the
  frozen reference
- Original `samp.dll` SHA-256:
  `b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`
- Probe version: `1.0.0`
- Probe SHA-256:
  `a46c399077df45f7b423665ac7fc8ec73f1b8c57643e95b36230698bb20039fa`
- Probe compiler: Microsoft Visual C++ .NET 2003, x86
- ASI loader: Ultimate ASI Loader `v9.7.2`, official Win32 release
- Loader archive SHA-256:
  `0f34758b30eaa0efb59f7ae04100db789914e1a08891b89878b8fdb189c2a7c5`
- Deployed `dinput8.dll` SHA-256:
  `c7277e832f6f07af64903a99ecebab2936260cbf55eda70787c5d7b2d5b9fe60`

## Procedure

1. Build and deploy the probe with `install_trace_environment.ps1`.
2. Launch `launch-trace.cmd`, targeting `127.0.0.1:7777`.
3. Allow the probe worker to complete its single snapshot.
4. Run `verify_passive_probe.ps1`.
5. Terminate only `gta_sa.exe`; keep the local server active.

## Result

`PASS`

- Trace UTC: `2026-07-13T22:02:21.114Z`
- Probe sessions: `1` complete begin/end pair
- Original `samp.dll` found after: `0 ms`
- PE machine: `0x014C` (x86)
- PE timestamp: `0x6372C39E`
- Entry RVA: `0x000CBC90`
- Preferred image base: `0x10000000`
- Runtime image base in this run: `0x0C0E0000`
- Image size: `0x0027E000`
- Sections: `.text`, `.rdata`, `.data`, `.rsrc`, `.reloc`
- Loaded modules recorded: `80`, including the original `samp.dll`, the
  pinned loader, and `samp-r5-passive-probe.asi`
- Trace SHA-256:
  `37d741853402c56d3da8583f5033e8bd35f60fb039b29518e75dc08c82fd3f9d`

The unsanitized raw runtime log is retained locally at
`private/traces/001-original-load.log` and is excluded from version control.
