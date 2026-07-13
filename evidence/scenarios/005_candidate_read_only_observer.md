# Scenario 005: candidate runtime identity gate and read-only GTA observer

## Purpose

Verify that the candidate DLL computes the complete GTA executable SHA-256 at
runtime, permits version-specific address reads only after an exact match, and
records GTA initialization state without writes or hooks.

## Build

- Candidate version: `0.0.2-observer`
- Candidate size: `61,440` bytes
- Candidate SHA-256:
  `00e2ef5a94949bf97f122f5ab497dc8f05efeeac6e50c1682fd4fddae3813a97`
- GTA expected and observed SHA-256:
  `a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26`
- GTA observed size: `14,383,616` bytes
- Behavior: runtime hashing and `ReadProcessMemory` observation only; no hooks,
  GTA writes, or network activity

The in-repository SHA-256 implementation passed the empty, `abc`, and
multi-block NIST-style known vectors, with input supplied one byte at a time.

## Procedure

1. Run `tools/run_unit_tests.sh`.
2. Build and deploy with `build_deploy_candidate.ps1`.
3. Launch the candidate against `127.0.0.1:7777`.
4. Let the observer sample the version-gated GTA addresses for five seconds.
5. Run `verify_candidate_bootstrap.ps1` while GTA is alive.
6. Preserve the log privately and terminate GTA.

## Result

`PASS`

- GTA process ID: `6712`
- Process responding: `True`
- Runtime GTA identity: `verified`
- First and only observed GTA state: `0`
- GTA ready flag: `1`
- Other sampled GTA flags: `0`, `0`
- Observation duration: `5,000 ms`
- State changes recorded: `1` (initial sample only)
- Final state: `0`
- Candidate log SHA-256:
  `099dc8ed5182a2092ab7e87b2599c8a5a99c895052e617a5669798c9698ed28a`

The original client trace reached `5 → 6 → 7 → 8`, while this write-free
candidate remained at `0`. This demonstrates that the original client actively
starts the GTA/SA-MP bootstrap state machine; those transitions are not reached
by merely loading a replacement DLL.

The raw trace is retained at `private/traces/004-candidate-observer.log` and is
excluded from version control. GTA was stopped after verification; the local
server remained active.
