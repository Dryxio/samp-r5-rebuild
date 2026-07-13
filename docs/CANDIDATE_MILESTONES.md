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

## Next: 0.0.2-observer

The next candidate should add read-only, version-gated GTA observation:

1. verify the complete GTA executable SHA-256 at runtime;
2. refuse all absolute GTA addresses on identity mismatch;
3. observe and log GTA states without modifying them;
4. establish a subsystem lifecycle and reversible teardown scaffold;
5. preserve the 0.0.1 parser and bootstrap tests.

The first GTA write or hook remains a later, separately reviewed milestone.
