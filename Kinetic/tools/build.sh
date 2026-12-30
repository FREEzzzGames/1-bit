#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"/..
root=$PWD
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
mkdir -p "$stage/bl" "$stage/wabt" build Cardputer
fetch() {
  curl -fsSL --retry 4 -o "$stage/a.tgz" "$1"
  echo "$2  $stage/a.tgz" | sha256sum -c -
  tar -xzf "$stage/a.tgz" -C "$stage/$3"
}
fetch https://github.com/anomalyco/blood/releases/download/v0.0.28/blood-0.0.28-linux-x86_64.tar.gz 6722f48ec0407017595c0539682077132385607710f1657e3766884a6483365b bl
fetch https://github.com/WebAssembly/wabt/releases/download/1.0.42/wabt-1.0.42-linux-x64.tar.gz 84895407a6bbb80e918f33b16b2fb2206021c150b6bc9ff6f761263a745ab131 wabt
export PATH="$(dirname "$(find "$stage/bl" -name blood -type f | head -1)")":"$(dirname "$(find "$stage/wabt" -name wasm2c -type f | head -1)")":$PATH
blood --version
clang --version
wasm-ld --version
wasm2c --version
cp tools/link.py "$stage/kinetic-ld"
chmod +x "$stage/kinetic-ld"
cd engine
blood check
blood test
BLOOD_CPU=-mno-simd128 BLOOD_WASM_LD="$stage/kinetic-ld" blood build kinetic.frame --cdylib --target wasm32-unknown-unknown -o "$root/build/kinetic.wasm"
cd ..
wasm-objdump -x build/kinetic.wasm | grep -E 'memory\[|__heap_base|frame>|Import\['
node tools/check.mjs
node tools/stress.mjs
node tools/trace.mjs
wasm2c build/kinetic.wasm -n flux -o Cardputer/flux.c
rt=$(find "$stage/wabt" -name wasm-rt.h | head -1)
if [ -z "$rt" ]; then
  curl -fsSL --retry 3 https://raw.githubusercontent.com/WebAssembly/wabt/1.0.42/wasm2c/wasm-rt.h -o "$stage/wasm-rt.h"
  rt="$stage/wasm-rt.h"
fi
{ echo '#define WASM_RT_USE_MMAP 0'; echo '#define WASM_RT_MEMCHECK_BOUNDS_CHECK 1'; cat "$rt"; } > Cardputer/wasm-rt.h
grep "w2c_flux_frame(" Cardputer/flux.h
wc -c build/kinetic.wasm Cardputer/flux.c
cc -std=gnu17 -O2 -fstack-usage -c Cardputer/flux.c -o build/flux.o
sort -k2 -nr build/flux.su | sed -n "1,4p"

cc -std=gnu17 -O2 -Wall -Werror -ICardputer Cardputer/machine.c build/flux.o tools/play.c -lm -o build/play
build/play
