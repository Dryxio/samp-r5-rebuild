# SA-MP 0.3.7-R5 client rebuild

From-scratch, evidence-driven reconstruction of a functional Win32 `samp.dll`
replacement for SA-MP 0.3.7-R5.

## Current milestone

The frozen reference, deterministic local server, and isolated trace
installation are operational. The original bootstrap is mapped, and the first
from-scratch candidate `samp.dll` now loads successfully through the original
launcher. Version `0.0.1-bootstrap` provides logging, bounded launch parsing,
and worker startup with no GTA hooks or networking. The next milestone is a
read-only, runtime-hash-gated GTA observer.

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
