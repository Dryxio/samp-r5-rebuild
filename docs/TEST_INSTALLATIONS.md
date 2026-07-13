# Reference and candidate installations

## Installations

- Frozen reference: `C:\dev\GTA-SA`
- Development candidate: `C:\dev\SAMP-CANDIDATE`
- Instrumented original clone: `C:\dev\SAMP-TRACE`
- Launch tools: `C:\dev\samp-tools`

## Launch

- Original reference: `C:\dev\samp-tools\launch-reference.cmd`
- Development candidate: `C:\dev\samp-tools\launch-candidate.cmd`
- Instrumented original: `C:\dev\samp-tools\launch-trace.cmd`

Both connect directly to `rp.valrisegaming.com:7777` by default. The launcher
resolves the hostname to IPv4 because the legacy R5 command-line parser expects
an `IPv4:port` first argument.

The trace launcher targets `127.0.0.1:7777` by default. It uses a clone of the
original installation containing only the pinned ASI loader, the passive probe,
and trace output. The frozen reference is never instrumented.

Pass another endpoint as the first argument for local scenarios:

```bat
C:\dev\samp-tools\launch-candidate.cmd 127.0.0.1:7777
```

All launchers refuse to switch while `samp.exe` or `gta_sa.exe` is active.
They update only the current user's SA-MP game path, ensure the required Windows
ARM compatibility values exist, and start `samp.exe` from the selected root.

The reference and trace launchers additionally verify the SHA-256 identities
of `gta_sa.exe`, `samp.exe`, and `samp.dll` before launch. They fail closed if
their original core has been modified.

After automated launcher validation, the registry was restored to the original
reference path: `C:\dev\GTA-SA\gta_sa.exe`.
