#!/bin/sh
set -eu
cd "$(dirname "$0")"
root=$PWD
cd "$1"
cargo build --release --features c-api
clang -O2 -fobjc-arc -framework Foundation -framework Security -framework CoreFoundation -Iinclude "$root/voice.m" target/release/libtinyasr.a -o "$root/Rex3DS-Voice"
