#!/bin/sh
# build-windows.sh - 2026-12-23 - G. R. Akhtar
# Builds shalimar.exe for Windows x64 with GRIDE's own toolchain - cpp11, masm
# and link - on any machine: sh tools/build-windows.sh <toolchain folder> <output folder>
set -e
TOOLCHAIN=$(cd "${1:?name the folder gride-toolchain.sh made}" && pwd)
mkdir -p "${2:?name the output folder}"
OUT=$(cd "$2" && pwd)
cd "$(dirname "$0")/.."

MODULES="common frontend/lexer frontend/ast interface frontend/sema frontend . irgen backend driver"
INCLUDES=$(for module in $MODULES; do printf -- "-Ishalimar/%s " "$module"; done)
WORK="$OUT/work"
rm -rf "$WORK"; mkdir -p "$WORK"

for module in $MODULES; do
    for source in shalimar/$module/*.cpp; do
        stem=$(basename "$source" .cpp)
        "$TOOLCHAIN/bin/cpp11" -S -arch x86_64-windows -masm=masm -nologo -O2 $INCLUDES "$source" -o "$WORK/$stem.asm"
        "$TOOLCHAIN/bin/masm" -t x64 "$WORK/$stem.asm" -o "$WORK/$stem.obj"
    done
done

LIB="$TOOLCHAIN/lib/x86_64-windows"
"$TOOLCHAIN/bin/link" /nologo /subsystem:console /stack:8388608 "/out:$OUT/shalimar.exe" "$WORK"/*.obj \
    "$LIB/grtstart.lib" "$LIB/grtcompat.lib" "$LIB/grtcxx.lib" "$LIB/grtc.lib" "$LIB/grtwin.lib" "$LIB/kernel32.lib"
mkdir -p "$OUT/lib/x86_64-windows" "$OUT/lib/tms6747"
cp "$LIB"/*.lib "$OUT/lib/x86_64-windows/"
cp "$TOOLCHAIN/lib/tms6747"/*.lib "$OUT/lib/tms6747/"
rm -rf "$WORK"
echo "shalimar.exe for Windows, and the libraries it links with, are in $OUT"
