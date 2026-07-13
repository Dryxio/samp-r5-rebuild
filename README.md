# SA-MP 0.3.7-R5 client rebuild

From-scratch, evidence-driven reconstruction of a functional Win32 `samp.dll`
replacement for SA-MP 0.3.7-R5.

## Current milestone

The frozen reference, deterministic local server, and isolated trace
installation are operational. The original bootstrap is mapped, and the
from-scratch candidate `samp.dll` loads successfully through the original
launcher. Version `0.0.3-state-bridge` now verifies the full GTA identity,
memory-region protections, and the exact 30-byte R5 opcode signature before its
only GTA write: an atomic state transition from `0` to `5`. Unmodified GTA then
advanced through `5 → 6 → 7`; the candidate deliberately did not force state
`8`. The next milestone is to characterize and decompose the original
post-state-`7` integration boundary before reproducing any hook or patch batch.

## Repository boundaries

- Original executables, DLLs, game assets, captures containing private data,
  and local reverse-engineering databases stay under `private/` and are never
  committed.
- Behavior claims must identify their evidence: static observation, runtime
  trace, protocol capture, public reference, inference, or pending validation.
- The initial objective is functional drop-in compatibility. Byte-identical PE
  reproduction and third-party internal-RVA compatibility are separate goals.

## Layout

- `src/` and `include/`: replacement implementation.
- `specs/`: implementation-facing behavioral specifications.
- `evidence/`: sanitized manifests and differential results.
- `tests/`: unit, protocol, differential, and scenario tests.
- `testbed/`: deterministic local server scenarios.
- `tools/`: build, deploy, probe, trace, and inspection tools.
- `docs/`: target definition and engineering decisions.
