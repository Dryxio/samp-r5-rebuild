# SA-MP R5 reference baseline

The full generated manifest remains inside the Windows test VM at:

`C:\dev\samp-r5-reference-baseline\game-files-sha256.csv`

## Manifest identity

- Manifest SHA-256: `a99e613823d6ddfcea7802f9d4b8aa2cff502c0717401a8d7ad8357eb674ea2d`
- Files: `433`
- Total bytes: `5,057,226,709`
- Capture time (UTC): `2026-07-13T21:41:13.1774830Z`
- Game root: `C:\dev\GTA-SA`
- Windows: Windows 11 Professional ARM64, build `26200`
- Host CPU exposed to the VM: Apple Silicon
- DirectPlay: enabled (verified separately with elevated inspection)
- `gta_sa.exe` and `samp.exe`: `ARM64CHPEDISABLED`

## Critical files

| Relative path | Bytes | SHA-256 |
|---|---:|---|
| `gta_sa.exe` | 14,383,616 | `a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26` |
| `samp.exe` | 412,672 | `910227f4b451e3ecd1e0c8565fb2951e1f34164c2f441c6f384ee343b414a1b4` |
| `samp.dll` | 1,204,224 | `b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2` |
| `samp.saa` | 2,689,408 | `596895c61a70f558a9ad6b9b44cb5c9ac4b374e95ee2266ac9c88585898f8ae7` |
| `bass.dll` | 92,216 | `3f04620d6627abe5c3b4747faf26603ab7a006c81b2021ab4689bdd7033bb4cd` |
| `SAMP\SAMP.img` | 47,261,696 | `7755badde82981616e6cdfe7f4be37ded413979f7c881e35ad63b758ca787d2f` |
| `SAMP\SAMPCOL.img` | 3,305,472 | `aa6dabfb4b38e3b79949bbb3aa4f90c7e4fd3909feed37335b2d656e73089490` |
| `SAMP\SAMP.ide` | 89,347 | `dd66aa822943526dffe0f80af88547615672c9bb6e9f3fcfde6d6f8b860f93f5` |
| `SAMP\SAMP.ipl` | 2,291 | `a0c31a4593de2ffe6dc734eae06c3794dcec985f53a4e985f6b895789847a26d` |

## Candidate seed copy

- Path: `C:\dev\SAMP-CANDIDATE`
- Generated manifest: `C:\dev\samp-candidate-baseline\game-files-sha256.csv`
- Manifest SHA-256: `a99e613823d6ddfcea7802f9d4b8aa2cff502c0717401a8d7ad8357eb674ea2d`
- Differential result: `433` files compared, `0` path/length/SHA-256 differences.
- Candidate `samp.dll` SHA-256 before replacement work: `b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`.
- Registry was not changed while creating or verifying this copy.

## Instrumented trace seed copy

- Path: `C:\dev\SAMP-TRACE`
- Generated seed manifest: `C:\dev\samp-r5-trace-baseline\game-files-sha256.csv`
- Differential result before instrumentation: `433` files compared, `0`
  path/length/SHA-256 differences.
- Only this clone receives observation tooling; the frozen reference remains
  unchanged.
