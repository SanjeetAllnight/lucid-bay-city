#!/usr/bin/env bash
# Small native checks. No editor, content rebuild or graphics device required.
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/ue/detail
mkdir -p "$out"
for test in street_lod street_packing street_pattern street_resolution street_water transit errands lanes willow city_book; do
    "${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra "tests/$test.cpp" -o "$out/$test"
    "$out/$test"
    echo "$test passed"
done
