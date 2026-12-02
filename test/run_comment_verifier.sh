#!/usr/bin/env sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CXX=${CXX:-c++}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

cd "$ROOT"

echo "[1/5] Build and run modular-header verifier"
"$CXX" -std=c++17 -DSSP_DISABLE_FAST_FLOAT -I"$ROOT/include" \
    "$ROOT/test/comment_verifier.cpp" -o "$TMP/modular"
"$TMP/modular"

echo "[2/5] Build and run single-header verifier"
"$CXX" -std=c++17 -DSSP_USE_SINGLE_HEADER \
    "$ROOT/test/comment_verifier.cpp" -o "$TMP/single-header"
"$TMP/single-header"

echo "[3/7] Check modular quote conflict is rejected at compile time"
if "$CXX" -std=c++17 -c "$ROOT/test/compile_fail/comment_quote_conflict.cpp" \
    -o "$TMP/quote-conflict.o" >"$TMP/quote.log" 2>&1; then
    echo "ERROR: comment/quote conflict unexpectedly compiled" >&2
    exit 1
fi
grep -q "comment characters cannot overlap quote characters" "$TMP/quote.log"

echo "[4/7] Check modular escape conflict is rejected at compile time"
if "$CXX" -std=c++17 -c "$ROOT/test/compile_fail/comment_escape_conflict.cpp" \
    -o "$TMP/escape-conflict.o" >"$TMP/escape.log" 2>&1; then
    echo "ERROR: comment/escape conflict unexpectedly compiled" >&2
    exit 1
fi
grep -q "comment characters cannot overlap escape characters" "$TMP/escape.log"

echo "[5/7] Check single-header quote conflict is rejected at compile time"
if "$CXX" -std=c++17 -DSSP_USE_SINGLE_HEADER -c "$ROOT/test/compile_fail/comment_quote_conflict.cpp" \\
    -o "$TMP/quote-conflict-single.o" >"$TMP/quote-single.log" 2>&1; then
    echo "ERROR: single-header comment/quote conflict unexpectedly compiled" >&2
    exit 1
fi
grep -q "comment characters cannot overlap quote characters" "$TMP/quote-single.log"

echo "[6/7] Check single-header escape conflict is rejected at compile time"
if "$CXX" -std=c++17 -DSSP_USE_SINGLE_HEADER -c "$ROOT/test/compile_fail/comment_escape_conflict.cpp" \\
    -o "$TMP/escape-conflict-single.o" >"$TMP/escape-single.log" 2>&1; then
    echo "ERROR: single-header comment/escape conflict unexpectedly compiled" >&2
    exit 1
fi
grep -q "comment characters cannot overlap escape characters" "$TMP/escape-single.log"

echo "[7/7] Verify generated single header is up to date"
python3 script/single_header_generator.py > "$TMP/ssp.hpp"
diff -u ssp.hpp "$TMP/ssp.hpp"

echo "All offline comment feature checks passed."
