# Scenario 006: signature-gated candidate state bridge

## Purpose

Verify the first and only candidate GTA write: a fail-closed, atomic transition
from state `0` to state `5`, followed by observation of GTA's unmodified state
machine. Confirm that the candidate installs no hook, applies no patch batch,
and does not force state `8`.

## Build

- Candidate version: `0.0.3-state-bridge`
- Compiler: Microsoft Visual C++ .NET 2003, x86, `/W4`
- Candidate size: `61,440` bytes
- Candidate SHA-256:
  `ab09c044055ae56369721279efc10edf828886fde1717ed2fb0559c5b1a19273`
- GTA SHA-256:
  `a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26`
- Expected signature address: `0x00747483`
- State address: `0x00C8D4C0`
- Behavior: exact identity/page/signature/state gates, one CAS `0 → 5`, then
  observation only

Platform-neutral tests passed for launch parsing, SHA-256, bridge guards, and
all 30 individual signature-byte mutations. The bridge tests also reject RWX,
execute-write-copy, execute-only, guard, no-access, incorrect region type, and
incorrect state pages.

## Procedure

1. Run `tools/run_unit_tests.sh`.
2. Build and deploy with `build_deploy_candidate.ps1`.
3. Have `verify_candidate_bootstrap.ps1` truncate the logical log to zero bytes
   and create a unique scenario session.
4. Launch the candidate directly and bind the session to its PID, process start
   time, build time, and log timestamps.
5. Require one ordered session with monotonic records, one successful CAS, the
   exact state sequence, and a live signature reread.
6. Stop GTA in the verifier's cleanup block and require confirmed teardown
   before emitting `PASS`.

## Result

`PASS`, independently reviewed.

- Session ID: `a77b6e6eb5e94563aa9faf2ee6e47546`
- GTA process ID: `3996`
- Scenario launch: `2026-07-13T22:45:27.322Z`
- Process start: `2026-07-13T22:45:27.843Z`
- First log record: `2026-07-13T22:45:27.932Z`
- Successful GTA compare-and-swap operations: `1`
- State immediately after CAS: `5`
- Observed states, exactly and in order: `5 → 6 → 7`
- Final state: `7`
- State-`8` evidence records: `0`
- Signature reread: unchanged
- GTA process stopped by verifier: `True`
- Raw log size: `5,165` bytes
- Raw log SHA-256:
  `7be40da8c800a1c817745253b6040fb59c6e98fed9e1ee508145eab621bcaf99`

An independent read-only review found that the only compiled candidate write to
GTA memory is the CAS from `0` to `5`. It found no hook, network code,
`VirtualProtect`, `WriteProcessMemory`, or forced state `8` in the nine compiled
source files.

The raw trace is retained at
`private/traces/006-candidate-state-bridge-strict.log` and excluded from version
control. GTA was stopped after verification; the local test server remained
active. The original and trace installations retained their frozen DLL hashes.

## Residual risks

- The build script's automatic forbidden-API scan currently covers only the
  bridge source; broaden it to all compiled sources before a playable-client
  milestone. Independent whole-build inspection covers this accepted scenario.
- The observer uses `Sleep(0)` during its first five seconds to capture the
  short-lived state `6`. This is acceptable diagnostic instrumentation but may
  consume a CPU core or perturb timing; replace or reduce it before gameplay.
