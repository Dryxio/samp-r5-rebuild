# Scenario 001: original R5 baseline smoke

Status: passed for connection, class selection, spawn, chat, and disconnect
observation.

## Environment

- Client root: `C:\dev\GTA-SA`
- Client: original SA-MP 0.3.7-R5
- Server: open.mp `v1.5.8.3079`, Windows x86
- Endpoint: `127.0.0.1:7777`
- Gamemode: `r5_baseline.amx`
- Player name: `Dryxio`

## Observed sequence

```text
[R5TEST] connect player=0 name=Dryxio
[R5TEST] request_class player=0 class=0
[R5TEST] request_spawn player=0
[R5TEST] spawn player=0 pos=1958.3782,1343.1572,15.3746 angle=270.0
[R5TEST] CHAT_ECHO player=0 text=baseline-chat
[R5TEST] disconnect player=0 reason=0
```

The client was force-closed after the chat check, so disconnect reason `0` is
recorded as the forced-close/timeout baseline. Graceful `/q` shutdown remains a
separate scenario.

## Result

- Direct reference launcher: passed.
- SA-MP 0.3.7 compatibility handshake: passed.
- Class request and spawn request: passed.
- Deterministic spawn coordinates: passed.
- Deterministic chat echo: passed.
- Server remained active after client termination: passed.
