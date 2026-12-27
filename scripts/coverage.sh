#!/bin/sh
set -eu
if [ "$(uname -s)" = Darwin ]; then
    export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
    export PATH="$(dirname "$(xcrun -f llvm-cov)"):$PATH"
fi
dir=build/coverage
mkdir -p "$dir"
set -- src/client.c src/mindle.c src/network.c src/protocol.c
clang -std=c11 -O0 -g -fprofile-instr-generate -fcoverage-mapping -D_DEFAULT_SOURCE \
    -pthread -Isrc -Ivendor tests/client_test.c "$@" -lm -o "$dir/client-test"
LLVM_PROFILE_FILE="$dir/run.profraw" python3 tests/fixture.py "$dir/client-test"
llvm-profdata merge -sparse "$dir/run.profraw" -o "$dir/run.profdata"
llvm-cov report "$dir/client-test" -instr-profile="$dir/run.profdata" "$@" src/contact.h
llvm-cov export -summary-only "$dir/client-test" -instr-profile="$dir/run.profdata" \
    "$@" src/contact.h > "$dir/summary.json"
python3 scripts/badges.py "$dir/summary.json"
