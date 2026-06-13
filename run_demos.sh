#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

if [[ ! -x build/jsruntime ]]; then
  chmod +x build.sh 2>/dev/null || true
  ./build.sh
fi

EXE="./build/jsruntime"

run_demo() {
  echo
  echo "========================================"
  echo "  jsruntime demo: $1"
  echo "  Command: jsruntime demos/$2"
  echo "========================================"
  "$EXE" "demos/$2"
}

run_demo "if / else"              demo_if_else.js
run_demo "for loops"              demo_for_loops.js
run_demo "functions"              demo_functions.js
run_demo "arrays"                 demo_arrays.js
run_demo "map / filter / reduce"  demo_map_filter_reduce.js

echo
echo "All demos finished."
