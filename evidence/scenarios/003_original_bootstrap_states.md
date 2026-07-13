# Scenario 003: original R5 bootstrap-state trace

## Purpose

Corroborate the static bootstrap map by sampling the original client's launch
globals, detected GTA variant, and GTA initialization state without hooks or
process-memory writes.

## Environment

- Original client clone: `C:\dev\SAMP-TRACE`
- Original `samp.dll` SHA-256:
  `b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`
- GTA executable SHA-256:
  `a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26`
- Probe version: `1.0.0`
- Probe SHA-256:
  `dd010bb2f0f644fdf8613a97ecd325f137ece69a763b02e71ab4f2092eed6bda`
- Probe behavior: read-only `ReadProcessMemory` sampling; no hooks, no process
  memory writes, and no network interception
- Target: local open.mp server at `127.0.0.1:7777`

## Result

`PASS`

The captured launch globals matched the launcher:

- mode `c`: `1`
- alternate mode `d`: `0`
- host: `127.0.0.1`
- port: `7777`
- nickname: `Dryxio`
- optional `l` value: `0`
- optional `z` string: empty

The original client selected GTA variant `1`. Its second root pointer was
already non-null when sampling began.

| Probe-relative time | Observation |
|---:|---|
| `11.610 ms` | GTA state `5` |
| `11.667 ms` | GTA variant `1` |
| `1,872.953 ms` | GTA state `6` |
| `1,888.899 ms` | GTA state `7` |
| `1,889.025 ms` | SA-MP post-ready global becomes `1` |
| `1,889.048 ms` | GTA flag at `0x00BA677B` becomes `1` |
| `1,935.184 ms` | GTA state `8` |
| `1,935.433 ms` | GTA flag at `0x00BA677B` returns to `0` |
| `3,942.279 ms` | observation closes after a 2-second settled-state window |

This adds the previously unobserved intermediate state `6`. State `7` lasted
about `46.3 ms` before the original client completed its post-ready patch
batches and wrote state `8`.

- Raw trace SHA-256:
  `ecafb4a615e31dcf9ea85b96a9d7f05e092c9710adbd6ad463cac1e4a06c1fb7`
- Automated verifier: `tools/windows/verify_bootstrap_probe.ps1`
- Unsanitized trace retained locally at
  `private/traces/002-bootstrap-states.log` and excluded from version control

This scenario validates bootstrap sequencing only; it does not claim a complete
network/gameplay scenario.
