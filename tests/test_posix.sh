#!/usr/bin/env bash

set -euo pipefail

compilers=(gcc clang)
standards=(c99 c11 c17 c23)


for cc in "${compilers[@]}"; do
    for std in "${standards[@]}"; do
        echo "=== Testing ${cc} with -std=${std} ==="
        "$cc" -Wall -Wextra -pthread -std="${std}" test_lognest_posix.c -o test-posix
        ./test-posix
    done
done
