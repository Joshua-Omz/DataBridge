#!/usr/bin/env bash
set -u

BIN="./engine/build/databridge"

echo "=== 1. Validate simple JSON ==="
"$BIN" --in examples/simple.json --validate

echo "=== 2. Convert JSON -> XML ==="
"$BIN" --in examples/simple.json --to xml

echo "=== 3. Convert nested/repeated XML -> JSON ==="
"$BIN" --in examples/nested_repeated.xml --to json

echo "=== 4. Detect broken JSON (expect exit code 2) ==="
"$BIN" --in examples/broken_syntax.json --validate || echo "Caught expected validation exit code: $?"

echo "=== 5. Verify unreachable exchange error path (expect exit code 3) ==="
"$BIN" --in examples/simple.json --to xml --exchange https://127.0.0.1:59999/unreachable >/dev/null || echo "Caught expected exchange failure exit code: $?"

if [ "${RUN_EXTERNAL_EXCHANGE:-0}" = "1" ]; then
  echo "=== 6. Live external HTTPS exchange (https://httpbin.org/post) ==="
  "$BIN" --in examples/simple.json --to xml --exchange https://httpbin.org/post
fi
