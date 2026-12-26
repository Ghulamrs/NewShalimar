#!/bin/sh
# build-windows.sh - 2026-12-23 - G. R. Akhtar
# Builds shalimar.exe for Windows x64 with GRIDE's own toolchain - cpp11, masm
# and link - on any machine: sh tools/build-windows.sh <toolchain folder> <output folder>
set -e
TOOLCHAIN=$(cd "${1:?name the folder gride-toolchain.sh made}" && pwd)
mkdir -p "${2:?name the output folder}"
OUT=$(cd "$2" && pwd)
cd "$(dirname "$0")/.."

FOLDERS="shalimar shalimar/parser shalimar/sema shalimar/irgen shalimar/interface shalimar/backend"
INCLUDES=$(for folder in $FOLDERS; do printf -- "-I%s " "$folder"; done)
WORK="$OUT/work"
rm -rf "$WORK"; mkdir -p "$WORK"

for folder in $FOLDERS; do
    for source in $folder/*.cpp; do
        stem=$(basename "$source" .cpp)
        "$TOOLCHAIN/bin/cpp11" -S -arch x86_64-windows -masm=masm -nologo -O2 $INCLUDES "$source" -o "$WORK/$stem.asm"
        "$TOOLCHAIN/bin/masm" -t x64 "$WORK/$stem.asm" -o "$WORK/$stem.obj"
    done
done

# cpp11 2.14 lets the linker merge the destructors of two files' classes of one name, though each is in an unnamed namespace.
SHARED=$(cat "$WORK"/*.asm | tr -d '\r' | grep '^PUBLIC.*_GLOBAL__N_1' | sort | uniq -d)
[ -z "$SHARED" ] || { echo "build-windows.sh: classes of one name in two files: $SHARED" >&2; exit 1; }

LIB="$TOOLCHAIN/lib/x86_64-windows"
"$TOOLCHAIN/bin/link" /nologo /subsystem:console /stack:8388608 "/out:$OUT/shalimar.exe" "$WORK"/*.obj \
    "$LIB/grtstart.lib" "$LIB/grtcompat.lib" "$LIB/grtcxx.lib" "$LIB/grtc.lib" "$LIB/grtwin.lib" "$LIB/kernel32.lib"
mkdir -p "$OUT/lib/x86_64-windows" "$OUT/lib/tms6747"
cp "$LIB"/*.lib "$OUT/lib/x86_64-windows/"
cp "$TOOLCHAIN/lib/tms6747"/*.lib "$OUT/lib/tms6747/"
rm -rf "$WORK"
echo "shalimar.exe for Windows, and the libraries it links with, are in $OUT"
