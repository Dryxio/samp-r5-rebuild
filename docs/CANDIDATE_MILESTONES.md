# Candidate milestones

## 0.0.1-bootstrap — passed

The first replacement `samp.dll` is a 32-bit Windows DLL built entirely from
the new repository. It contains four isolated modules:

- Windows DLL entry point;
- worker-thread runtime;
- bounded command-line parser;
- append-only bootstrap logger.

Implemented behavior:

- load through the original `samp.exe` launcher;
- keep `DllMain` limited to thread-notification disablement and worker creation;
- validate that the host is PE32 x86;
- parse `c`, `d`, `h`, `p`, `n`, `l`, and `z` switches with fixed bounds;
- validate client host/port/nickname presence and port range;
- avoid logging the optional `z` value because it may contain a secret;
- emit deterministic bootstrap phases;
- stop at a safe stub with no GTA hooks, GTA writes, or network activity.

## 0.0.2-observer — passed

The second replacement milestone adds:

- a dependency-free SHA-256 implementation with known-vector tests;
- full runtime hashing of `gta_sa.exe`;
- exact identity gating before any absolute GTA address is read;
- five seconds of read-only GTA state/flag observation;
- a loader-safe stop request used during process detach.

The verified candidate remained at GTA state `0`. The original-client trace
reached `5 → 6 → 7 → 8`, proving that original SA-MP actively starts this state
machine.

## 0.0.3-state-bridge — passed

The third replacement milestone makes the first controlled GTA write:

1. require the runtime GTA hash gate;
2. verify the expected opcode signature used by original R5 for GTA variant 1;
3. verify the expected image types, memory states, and page protections;
4. require state `0` at absolute GTA state address `0x00C8D4C0`;
5. perform one atomic compare-and-swap from state `0` to state `5`;
6. observe whether unmodified GTA advances to states `6` and `7`;
7. install no hooks and perform no other GTA patches;
8. log and fail closed on every unexpected byte, page, or state.

The strict VM scenario passed. It observed exactly one successful CAS followed
by states `5 → 6 → 7`, with final state `7` and no evidence of state `8`. The
signature remained intact when reread directly from the live process. GTA was
then stopped and the frozen original installations remained unchanged.

The verifier starts from an empty log, creates a unique session, binds its
records to the launched PID and timestamps, requires monotonic ordered records,
and emits `PASS` only after confirming process teardown.

## Next: 0.0.4-post-ready-boundary

Do not force state `7 → 8`. The original client performs a substantial
post-ready integration phase between those states, including patch/hook batches
and client-owned resource construction. The next milestone should remain
diagnostic and decompose that boundary:

1. map the ordered original actions after state `7` and before state `8`;
2. identify the smallest externally observable prerequisite for later network
   and UI work;
3. separate required compatibility behavior from optional original patches;
4. define one narrowly scoped, reversible candidate experiment;
5. keep networking, hooks, and patch batches disabled until each has its own
   evidence and review gate.

Before a playable-client milestone, also broaden the automated forbidden-API
audit to every compiled source file and replace the diagnostic five-second
`Sleep(0)` sampling window with a lower-impact observation mechanism.
