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
