# Client bootstrap compatibility specification

Status: evidence-backed through candidate `0.0.3-state-bridge`.

## Reference identity

This specification applies only to original `samp.dll` SHA-256
`b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2`
and the frozen GTA-SA 1.0 US executable in the test VM.

## Observable requirements

A replacement bootstrap must eventually provide the following externally
observable behavior:

1. Load as a 32-bit Windows DLL in the frozen GTA process.
2. Accept process attach and return success without blocking the loader for GTA
   readiness.
3. Parse the normal `-c -n <name> -h <host> -p <port>` launch form.
4. Preserve bounded copies of all server address, nickname, and optional launch
   values.
5. Start initialization outside loader lock.
6. Validate the supported GTA executable before using version-specific absolute
   addresses or installing any integration point.
7. Fail closed with an explicit log if the GTA identity is unsupported.
8. Move through deterministic, logged bootstrap phases equivalent to:
   command parsed, resources ready, GTA validated, GTA ready, integration ready.
9. Keep all GTA writes and hooks version-gated and reversible.
10. Permit deterministic teardown between test runs.

## Non-requirements for the first replacement milestone

- Matching the original preferred image base.
- Reproducing the original CRT wrapper or internal object layout.
- Reproducing unsafe unbounded command-line copying.
- Applying the original patch batches wholesale.
- Preserving third-party plugins that depend on original internal RVAs.

## Candidate coverage

Version `0.0.3-state-bridge` passes a strict real-VM scenario through the
original `samp.exe`. In addition to bounded parsing, PE32 inspection, and full
runtime SHA-256 verification, it fail-closes unless all of the following hold:

- exact supported GTA file size, hash, PE type, image base, and image size;
- signature region is committed `MEM_IMAGE` with base protection
  `PAGE_EXECUTE_READ`;
- all 30 expected bytes match at GTA address `0x00747483`;
- state region is committed writable `MEM_IMAGE`;
- current state at `0x00C8D4C0` is exactly `0`.

After those gates, the candidate performs one atomic compare-and-swap from
state `0` to `5`. The strict scenario observed exactly `5 → 6 → 7`, final state
`7`, no state `8`, and an unchanged signature. It performs no hooks, patch
batches, resource construction, or networking.

State `8` is not a safe shortcut. The original client performs its post-ready
integration work between observed states `7` and `8`; that boundary must be
decomposed before the candidate reproduces any part of it.

## Original runtime sequence

The read-only bootstrap probe has now confirmed:

- normal launch globals at RVAs `0x0026DFE8` through `0x0026E3F8`;
- detected GTA variant `1` at RVA `0x0026EB28`;
- the state sequence `5 → 6 → 7 → 8` at absolute GTA address
  `0x00C8D4C0`;
- the SA-MP post-ready global changing to `1` immediately after state `7`;
- approximately `46.3 ms` between observed states `7` and `8` in the baseline
  VM run.

The trace clone, launcher, and deployment script guard every read with the
frozen `samp.dll` and `gta_sa.exe` hashes.
