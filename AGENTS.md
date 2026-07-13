# Agent rules

## Objective

Build a maintainable, functional drop-in replacement for the SA-MP 0.3.7-R5
client DLL.

## Ground truth

1. Runtime observations from the frozen original installation.
2. Static observations from the exact frozen `samp.dll`.
3. Sanitized golden traces and packet captures.
4. Public protocol and GTA-SA engine references.
5. Inferences, always marked as unverified.

## Working rules

- Work in small subsystem-owned modules; do not create a monolithic runtime.
- Record binary claims using module-relative RVAs and the reference SHA-256.
- Bounds-check every server-controlled field and bitstream read.
- Keep `DllMain` minimal and make all hooks reversible and version-gated.
- Prefer a logged safe stub over speculative behavior.
- Every implementation task must add an automated check or a deterministic
  in-game verification scenario.
- Do not commit or redistribute proprietary executables or game assets.

## Orchestration model

- The root agent is the project leader and context owner. It owns milestone
  selection, task decomposition, acceptance decisions, roadmap maintenance,
  evidence integration, and user-facing status.
- Delegate bounded execution and research tasks to worker agents. Give each
  task explicit scope, mutation permissions, deliverables, and stop conditions.
- Use an independent read-only reviewer for changes that write GTA memory,
  install hooks, parse network data, change protocol behavior, or materially
  weaken a runtime guard.
- A worker report is not acceptance. The leader accepts a milestone only after
  reviewing reproducible evidence and closing every blocking review finding.
- Keep proprietary raw traces and binaries under `private/`; the leader records
  sanitized conclusions progressively under `evidence/`, `specs/`, and `docs/`.
- The leader should preserve its high-level context by avoiding routine build,
  deployment, tracing, and implementation work when these can be delegated.
