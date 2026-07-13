# Tests

Run platform-neutral unit tests with:

```sh
tools/run_unit_tests.sh
```

The suite currently covers bounded launch parsing, streaming SHA-256 known
vectors, state-bridge host/page/region guards, and an individual negative
mutation at each of the 30 signature-byte positions.

Windows candidate deployment is verified in the VM with
`tools/windows/verify_candidate_bootstrap.ps1`. The verifier owns a fresh
session from process launch through confirmed teardown and requires the exact
state sequence and signature evidence for the current milestone.
