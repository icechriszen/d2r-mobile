#!/bin/bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT=${DM_GROWTH_TEST_OUT:-/private/tmp/d2r-growth-tests}
mkdir -p "$OUT"
FLAGS=(-g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Wextra -Werror -Wno-deprecated-declarations)
for NAME in core catalog; do
 clang "${FLAGS[@]}" "$ROOT/growth/dm_growth_core.c" "$ROOT/growth/tests/test_$NAME.c" -o "$OUT/$NAME"
 "$OUT/$NAME"
done
for NAME in store ui; do
 clang "${FLAGS[@]}" "$ROOT/growth/dm_growth_core.c" "$ROOT/growth/dm_growth_store.c" "$ROOT/growth/dm_growth_ui.c" "$ROOT/sync/dm_snapshot.c" "$ROOT/sync/vendor/cJSON.c" "$ROOT/growth/tests/test_$NAME.c" -o "$OUT/$NAME"
 "$OUT/$NAME"
done
