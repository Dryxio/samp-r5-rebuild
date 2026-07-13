#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
output="${TMPDIR:-/tmp}/samp-r5-test-launch-options"
sha_output="${TMPDIR:-/tmp}/samp-r5-test-sha256"
state_bridge_output="${TMPDIR:-/tmp}/samp-r5-test-state-bridge"

cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -I"$repo_root/include" \
  "$repo_root/src/bootstrap/launch_options.c" \
  "$repo_root/tests/unit/test_launch_options.c" \
  -o "$output"

"$output"

cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -I"$repo_root/include" \
  "$repo_root/src/crypto/sha256.c" \
  "$repo_root/tests/unit/test_sha256.c" \
  -o "$sha_output"

"$sha_output"

cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -I"$repo_root/include" \
  "$repo_root/src/bootstrap/state_bridge.c" \
  "$repo_root/tests/unit/test_state_bridge.c" \
  -o "$state_bridge_output"

"$state_bridge_output"
