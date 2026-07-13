#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
output="${TMPDIR:-/tmp}/samp-r5-test-launch-options"

cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -I"$repo_root/include" \
  "$repo_root/src/bootstrap/launch_options.c" \
  "$repo_root/tests/unit/test_launch_options.c" \
  -o "$output"

"$output"
