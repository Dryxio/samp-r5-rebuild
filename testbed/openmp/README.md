# Local open.mp testbed

Pinned server release: `v1.5.8.3079` (`open.mp-win-x86.zip`).

Official release: <https://github.com/openmultiplayer/open.mp/releases/tag/v1.5.8.3079>

Release asset SHA-256:

`d1b5ea1d09e7de0f144bf0055183e3ceaad5ff8a0a8e791021141e8973f84e03`

Installed `omp-server.exe` SHA-256:

`690363cc8d4708685eb2bfcfdc117abfc1293c5606fe5f8a4bbb3d53591c2829`

Compiled `r5_baseline.amx` SHA-256:

`a4a3c2fc7d0742a2d80fe4ddac9b72ac3fa798076b4e4612aa5e9dd0f3880d59`

The VM installation is local-only at `C:\dev\openmp-test-server` and binds to
`127.0.0.1:7777`. It is not announced publicly and has RCON disabled.

The first deterministic scenario is:

1. Connect with an SA-MP 0.3.7 client.
2. Select class `0` and spawn.
3. Observe `[R5TEST] SPAWN_OK`.
4. Send the exact text `baseline-chat`.
5. Observe the deterministic `[R5TEST] CHAT_ECHO` response.
6. Disconnect cleanly.

Use the existing launcher with a local endpoint:

```bat
C:\dev\samp-tools\launch-reference.cmd 127.0.0.1:7777
```

VM server controls:

```bat
C:\dev\samp-tools\start-openmp-test-server.cmd
C:\dev\samp-tools\stop-openmp-test-server.cmd
```
