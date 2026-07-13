# Replacement source

- `platform/windows/dllmain.c`: minimal Windows loader entry.
- `bootstrap/runtime.c`: worker lifecycle and safe-stub milestone.
- `bootstrap/launch_options.c`: bounded, platform-neutral launch parser.
- `logging/logger.c`: Windows bootstrap log sink.

No source file in milestone `0.0.1-bootstrap` hooks GTA, writes to GTA memory,
or performs network activity.
