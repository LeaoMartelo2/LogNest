#!/usr/bin/env bash

set -euo pipefail

export WINEDEBUG=-all
export WINEDLLOVERRIDES="ndis.sys="

standards=(c99 c11 c17 c23)

for std in "${standards[@]}"; do
    echo "=== testing win32 build from linux with -std=${std} ==="

    x86_64-w64-mingw32-gcc -Wall -Wextra -std=${std} test_lognest_win32.c -o test-win32.exe
    wine ./test-win32.exe
done

