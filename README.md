# SA-MP 0.3.7-R5 client rebuild

From-scratch, evidence-driven reconstruction of a functional Win32 `samp.dll`
replacement for SA-MP 0.3.7-R5.

## Current milestone

The frozen reference, clean candidate, deterministic local server, and isolated
trace installation are operational. The original PE surface, command parser,
startup thread, GTA variant selection, and runtime state sequence have been
mapped. The next milestone is a minimal candidate DLL that proves controlled
load, logging, launch parsing, and worker startup before any GTA hooks exist.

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
