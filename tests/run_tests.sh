#!/bin/bash

set -eu

cd "$(dirname "$0")"

run_test() {
    name="$1"

    echo "==============================================================================="
    echo "Running test for: $1"
    echo "==============================================================================="

    cd "$name" 2>&1 > /dev/null
    make clean > /dev/null
    make > /dev/null
    ./build/"$name"_test
    cd - 2>&1 > /dev/null
}

run_test bitset
run_test blind
run_test hand_levels
run_test card
run_test deck_view
run_test pool
run_test list
run_test util
run_test pack
run_test voucher
run_test tag
