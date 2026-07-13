# Static evidence 001: R5 PE surface and bootstrap

## Provenance

- Binary: private copy of `C:\dev\GTA-SA\samp.dll`
- SHA-256:
  `b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`
- File size: `1,204,224` bytes
- Tools: LLVM `objdump`, Ghidra `12.1.2`, and
  `tools/static/verify_r5_pe.py`
- Static capture date: `2026-07-14`

All addresses below are module-relative RVAs unless explicitly identified as
absolute GTA-SA addresses. Names beginning with `FUN_` or `DAT_` are temporary
analysis labels, not original symbols.

## PE surface

| Field | Value |
|---|---:|
| Machine | `0x014C` (x86) |
| Linker | Microsoft 7.10 |
| PE timestamp | `0x6372C39E` |
| Preferred image base | `0x10000000` |
| Entry point | `0x000CBC90` |
| Image size | `0x0027E000` |
| Checksum | `0x0012BA34` |
| DLL characteristics | `0x0000` |
| Exports | none |
| TLS directory/callbacks | none |
| Delay imports | none |
| Base relocations | present, RVA `0x00272000` |

| Section | RVA | Virtual bytes | Raw bytes | Flags |
|---|---:|---:|---:|---:|
| `.text` | `0x00001000` | `0x000E33C4` | `0x000E4000` | `0x60000020` |
| `.rdata` | `0x000E5000` | `0x00018F1E` | `0x00019000` | `0x40000040` |
| `.data` | `0x000FE000` | `0x0017256C` | `0x0001B000` | `0xC0000040` |
| `.rsrc` | `0x00271000` | `0x000006B0` | `0x00001000` | `0x40000040` |
| `.reloc` | `0x00272000` | `0x0000B9AE` | `0x0000C000` | `0x42000040` |

The import surface contains 320 entries across 11 libraries:

| Library | Imports |
|---|---:|
| `KERNEL32.dll` | 125 |
| `USER32.dll` | 88 |
| `d3dx9_25.dll` | 46 |
| `WSOCK32.dll` | 25 ordinal imports |
| `BASS.dll` | 17 |
| `GDI32.dll` | 10 |
| `ADVAPI32.dll` | 4 |
| `WINMM.dll` | 2 |
| `COMCTL32.dll` | 1 ordinal import |
| `PSAPI.DLL` | 1 |
| `SHELL32.dll` | 1 |

The WSOCK32 ordinal set resolves on the test VM to the expected Winsock 1.1
surface, including `accept`, `bind`, `connect`, `recv`, `recvfrom`, `send`,
`sendto`, `socket`, `select`, `WSAStartup`, `WSACleanup`, hostname/address
conversion, and error helpers.

## Startup chain

### PE entry and user DllMain

- `RVA 0x000CBC90` is the Visual C++ CRT entry wrapper.
- It invokes the user routine through the thunk at `RVA 0x000C5270`.
- The user `DllMain` body begins at `RVA 0x000C50C0`.
- On process attach, the module handle is stored at global RVA `0x0026EB38`.
- On process detach, cleanup is dispatched through `RVA 0x00062D90`.

### Command-line parser

`RVA 0x000C45B0` reads `GetCommandLineA`, clears its global launch-parameter
region, and recognizes both `-` and `/` prefixes:

| Switch | Destination/global effect | Confirmed interpretation |
|---|---|---|
| `c` | `RVA 0x0026DFEC = 1`, `0x0026DFE8 = 0` | normal client mode |
| `d` | inverse of `c` | alternate/debug mode; exact semantics unresolved |
| `h` | string at `RVA 0x0026E0F5` | server host |
| `p` | string at `RVA 0x0026E1F6` | server port |
| `n` | string at `RVA 0x0026E2F7` | nickname |
| `l` | parsed into `RVA 0x0026E3F8` | numeric value; exact semantics unresolved |
| `z` | string at `RVA 0x0026DFF4` | exact semantics unresolved |

The `c`, `h`, `p`, and `n` meanings are corroborated by the captured live
command line: `-c -n Dryxio -h 127.0.0.1 -p 7777`.

### Work performed during process attach

The user `DllMain` continues only when `c` or `d` mode is active, then:

1. installs an unhandled-exception filter at `RVA 0x00060970`;
2. derives `samp.saa` from its module path;
3. allocates `0x935` bytes and constructs a root object at
   global RVA `0x0026EB44`;
4. calls that object's virtual load routine with `samp.saa` and traps with
   `INT 3` if loading fails;
5. loads `gtaweap3.ttf` and `sampaux3.ttf` using `AddFontResourceA`;
6. initializes wrappers for `CreateFileA`, `ReadFile`, `GetFileSize`,
   `SetFilePointer`, `CloseHandle`, `GetFileType`, and `ShowCursor`;
7. allocates a second `0x142`-byte root object at global RVA `0x0026EBAC`;
8. starts `RVA 0x000C3A80` through the Visual C++ `__beginthread` runtime.

The first root object is very likely the `samp.saa` archive/resource manager,
but that class identity remains an inference until its vtable is mapped.

### Startup worker and GTA handoff

The worker at `RVA 0x000C3A80` has this observed sequence:

1. Call `RVA 0x000A0890` on the second root object.
2. Wait in 5 ms intervals until absolute GTA address `0x00C8D4C0` equals `7`.
3. Set the SA-MP global at RVA `0x0014FDA4` to `1`.
4. Call four post-ready initializers:
   - `RVA 0x000AAEB0`: large GTA patch/protection-write batch;
   - `RVA 0x000A62E0`: large GTA hook/trampoline installation batch;
   - `RVA 0x000B2550`: allocate and zero a `0xE0`-byte object;
   - `RVA 0x0009CF00`: build a large GTA animation lookup table from
     `group:name` strings.
5. Write GTA state `8` to `0x00C8D4C0` and update three GTA flags at
   `0x00BA6831`, `0x00BA67A4`, and `0x00BA677B`.
6. Exit the worker thread.

### GTA version validation

`RVA 0x000A0890` prepares several large tables and calls the validator at
`RVA 0x000AA710`. The validator:

- polls in 10 ms intervals for one of two opcode signatures at absolute GTA
  addresses `0x00747483` or `0x007474D3`;
- records GTA variant `1` or `2` at SA-MP global RVA `0x0026EB28`;
- changes the GTA state at `0x00C8D4C0` to `5`;
- applies early memory patches, including memory-pool sizing based on physical
  RAM;
- fails after approximately 60 seconds or once GTA signals an incompatible
  initialized state;
- displays the `GTA:SA v1.0 USA/EU` version error and terminates the process if
  validation fails.

## Embedded-string clusters

Static strings directly confirm these broad subsystems:

- SA-MP identity and connection lifecycle (`0.3.7-R5`, connect, retry,
  rejection, disconnect);
- RakNet/RCON and player-sync identifiers;
- GTA version validation and exception reporting;
- object/player/camera diagnostics;
- Direct3D/D3DX UI and rendering;
- BASS audio streams and 3D audio;
- `samp.saa`, SAMP image/IDE/IPL resources, fonts, chat log, and registry path;
- a large GTA animation-name table.

The embedded PDB path references an internal `sampcvs037R4` build tree. This is
an observed build-path string only; it does not override the binary's R5
identity, which is established by its hash and runtime version strings.

## Confidence and remaining unknowns

- PE facts, RVAs, call order, allocations, command switches, imports, and GTA
  absolute addresses above are directly observed.
- Temporary class/subsystem names are intentionally not assigned yet.
- The semantic purpose of each individual patch in `0x000AAEB0` and
  `0x000A62E0` remains unresolved.
- Runtime scenario 003 corroborates the command-parser globals, GTA variant `1`,
  and the fuller state sequence `5 → 6 → 7 → 8` without installing hooks.
