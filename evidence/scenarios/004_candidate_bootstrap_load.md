# Scenario 004: first from-scratch candidate DLL load

## Purpose

Prove that a newly implemented `samp.dll` can replace the original file in the
clean candidate installation, load inside the frozen GTA process, parse the
normal SA-MP command line, and complete a worker-thread bootstrap without hooks,
GTA memory writes, or networking.

## Build

- Candidate version: `0.0.1-bootstrap`
- Compiler: Microsoft Visual C++ .NET 2003, x86
- Candidate path: `C:\dev\SAMP-CANDIDATE\samp.dll`
- Candidate size: `53,248` bytes
- Candidate SHA-256:
  `21e4ae280c6021f94d78f430eccd1c021b1b7641294201f4d6b3bb88021be87a`
- Preferred image base: `0x10000000`
- Exports: none
- Original seed backup:
  `C:\dev\samp-r5-candidate-seed\samp-0.3.7-r5-original.dll`
- Build metadata:
  `C:\dev\samp-r5-build\candidate-bootstrap\build.json`

The frozen reference remained unchanged:

`C:\dev\GTA-SA\samp.dll` SHA-256
`b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`.

## Procedure

1. Run the native C89 launch-parser unit tests.
2. Build and deploy with `build_deploy_candidate.ps1`.
3. Confirm the candidate is PE32 x86 and differs from the original hash.
4. Launch `launch-candidate.cmd 127.0.0.1:7777`.
5. Run `verify_candidate_bootstrap.ps1` while GTA remains active.
6. Preserve the raw log privately, then terminate GTA.

## Result

`PASS`

- GTA process ID during verification: `8696`
- Process responding: `True`
- Host GTA image: PE32 x86 at base `0x00400000`
- Host timestamp: `0x427101CA`
- Host entry RVA: `0x00424570`
- Host image size: `0x01177000`
- Parsed mode: client (`c=1`, `d=0`)
- Parsed host: `127.0.0.1`
- Parsed port: `7777`
- Parsed nickname: `Dryxio`
- Unknown switches: `0`
- Final candidate phase: `safe_stub_ready`
- Candidate log SHA-256:
  `0546ba86a11dc63ede8677aa17ea6dc66175f5738224580719f03ed5d536464e`

No `dinput8.dll` or ASI plugin existed in the candidate root. This proves the
replacement DLL itself loaded; the instrumentation loader was not involved.

The raw log is retained at `private/traces/003-candidate-bootstrap.log` and is
excluded from version control. GTA was stopped after verification; the local
test server remained active.

This milestone intentionally does not connect to the server or render SA-MP UI.
