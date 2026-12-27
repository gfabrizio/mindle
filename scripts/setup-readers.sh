#!/bin/sh
set -eu
mkdir -p .local
if [ ! -x .local/tools/ziglang/zig ]; then
    uv pip install --target .local/tools ziglang==0.14.1
fi
fb=.local/FBInk
rev=c5235d1ba7d6b939924cca2508ec91f2e15eec03
if [ ! -d "$fb" ]; then
    git init "$fb"
    git -C "$fb" remote add origin https://github.com/NiLuJe/FBInk.git
    git -C "$fb" fetch --depth 1 origin "$rev"
    git -C "$fb" checkout --detach FETCH_HEAD
fi
test "$(git -C "$fb" rev-parse HEAD)" = "$rev"
git -C "$fb" submodule update --init --depth 1 stb i2c-tools
