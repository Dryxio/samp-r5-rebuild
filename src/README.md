# Replacement source

- `platform/windows/dllmain.c`: minimal Windows loader entry.
- `bootstrap/runtime.c`: worker lifecycle and milestone orchestration.
- `bootstrap/gta_observer.c`: runtime-hash-gated GTA state sampling.
- `bootstrap/state_bridge.c`: platform-neutral fail-closed page, signature,
  and state validation.
- `bootstrap/gta_state_bridge.c`: Win32 memory-region validation and the single
  atomic GTA state transition from `0` to `5`.
- `bootstrap/launch_options.c`: bounded, platform-neutral launch parser.
- `crypto/sha256.c`: dependency-free streaming SHA-256.
- `platform/windows/file_identity.c`: Win32 file hashing adapter.
- `logging/logger.c`: Windows bootstrap log sink.

Milestone `0.0.3-state-bridge` performs exactly one evidence-backed GTA write:
an atomic compare-and-swap from state `0` to `5`. It installs no hooks, applies
no patch batches, forces no state `8`, and performs no network activity.
