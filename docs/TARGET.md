# Frozen target

Status: installation baseline in progress.

## SA-MP reference

- Version: SA-MP 0.3.7-R5-1
- Installer SHA-256: `550321da5b10c472bc719bca2c0df74b240f80eff828079eb5253598fe112ae3`
- Installed `samp.dll` size: `1,204,224` bytes
- Installed `samp.dll` SHA-256: `b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`
- Installed `samp.exe` SHA-256: `910227f4b451e3ecd1e0c8565fb2951e1f34164c2f441c6f384ee343b414a1b4`

## Windows test environment

- Hypervisor: Parallels Desktop
- VM: `Windows 11`
- GTA-SA directory: `C:\dev\GTA-SA`
- Windows build: `10.0.26200.8655`
- `gta_sa.exe` size: `14,383,616` bytes
- `gta_sa.exe` SHA-256: `a559aa772fd136379155efa71f00c47aad34bbfeae6196b0fe1047d0645cbd26`

## First acceptance scenario

1. Launch `C:\dev\GTA-SA\samp.exe` manually.
2. Confirm that the SA-MP browser opens and GTA-SA starts through it.
3. Record any compatibility error or crash before modifying the installation.
4. Preserve installed-file hashes before any candidate deployment.

## Reference manifest

- Guest path: `C:\dev\samp-r5-reference-baseline`
- Complete file manifest: `game-files-sha256.csv`
- Manifest SHA-256: `a99e613823d6ddfcea7802f9d4b8aa2cff502c0717401a8d7ad8357eb674ea2d`
- Covered files: `433`
- Covered bytes: `5,057,226,709`
- Captured at: `2026-07-13T21:41:13.1774830Z`
