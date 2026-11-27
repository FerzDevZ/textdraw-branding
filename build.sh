#!/usr/bin/env bash
# Compile gate for this package: the demo must build with ZERO warnings.
#
# open.mp promotes several legacy natives to warnings, so "compiles with
# warnings" is not green here -- any warning fails the build.
#
#   ./build.sh                                  # -> build/hud_demo.amx
#   PAWNCC=/path/to/pawncc ./build.sh           # different compiler
#   OMP_INCLUDES=/path/to/omp-stdlib ./build.sh # different open.mp includes
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PAWNCC="${PAWNCC:-$HOME/samp-sdk/bin/pawncc}"
OMP_INCLUDES="${OMP_INCLUDES:-$HOME/samp-sdk/omp-stdlib}"
ENTRY="$ROOT/examples/hud_demo.pwn"
OUT="${OUT:-$ROOT/build/hud_demo.amx}"

[[ -x "$PAWNCC" ]] || { echo "pawncc not found: $PAWNCC" >&2; exit 1; }
[[ -d "$OMP_INCLUDES" ]] || { echo "open.mp includes not found: $OMP_INCLUDES" >&2; exit 1; }

mkdir -p "$(dirname "$OUT")"
rm -f "$OUT"

echo "== build: $ENTRY"
set +e
LOG="$("$PAWNCC" "$ENTRY" -i"$ROOT" -i"$OMP_INCLUDES" -d3 -o"$OUT" 2>&1)"
STATUS=$?
set -e
printf '%s\n' "$LOG"

if [[ $STATUS -ne 0 ]]; then
    echo "FAIL: pawncc exit $STATUS" >&2
    exit 1
fi

if grep -qE '(^|: )(warning|error) [0-9]+' <<<"$LOG"; then
    echo "FAIL: warning/error in compiler output" >&2
    exit 1
fi

[[ -s "$OUT" ]] || { echo "FAIL: $OUT was not produced" >&2; exit 1; }

echo "OK: $(basename "$OUT") ($(stat -c%s "$OUT") bytes), 0 errors, 0 warnings"
