#!/bin/sh
# gride.sh - 2026-12-23 - G. R. Akhtar
# The cases through GRIDE's toolchain: TOOLCHAIN=<folder> sh tests/gride.sh [folder of cases ...]
#   tms6747          asm6x, lnk6x, then sim6747 runs the image: it must print <name>.expected,
#                    or <name>.tms6747 where that target has its own answer
#                    a case the compiler refuses is counted; one it takes must have an .expected
#   x86_64-windows   masm, link; with RUN_WINDOWS=<how to run an .exe> it must print <name>.expected too
cd "$(dirname "$0")/.."
: "${TOOLCHAIN:?name the folder gride-toolchain.sh made with TOOLCHAIN=}"
[ $# -eq 0 ] && set -- tests/cases tests/load examples
OUT=tests/out-gride
mkdir -p $OUT
ran=0; linked=0; fail=0; refused=0
failed() { fail=$((fail + 1)); echo "FAIL $1 ($2)"; }

for folder in "$@"; do
for case in "$folder"/*.shm; do
    name=$(basename "$case" .shm)
    expected="${case%.shm}.expected"

    if ./shalimar.exe --check --target=tms6747 "$case" > /dev/null 2>&1; then
        if [ ! -f "$expected" ]; then
            failed "$case" "compiles, and no .expected says what it prints"
        elif ./shalimar.exe --target=tms6747 --toolchain="$TOOLCHAIN" "$case" -o "$OUT/$name.out" > "$OUT/$name.c6x" 2>/dev/null; then
            "$TOOLCHAIN/bin/sim6747" --run "$OUT/$name.out" >> "$OUT/$name.c6x" 2>&1 < /dev/null
            answer="${case%.shm}.tms6747"; [ -f "$answer" ] || answer="$expected"
            if cmp -s "$answer" "$OUT/$name.c6x"; then ran=$((ran + 1)); else failed "$case" "tms6747 output"; fi
        else
            failed "$case" "tms6747 did not build"
        fi
    else
        refused=$((refused + 1))
    fi
    [ -f "$expected" ] || continue

    ./shalimar.exe --check --target=x86_64-windows "$case" > /dev/null 2>&1 || continue
    if ! ./shalimar.exe --target=x86_64-windows --toolchain="$TOOLCHAIN" "$case" -o "$OUT/$name.exe" > "$OUT/$name.win" 2>/dev/null; then
        failed "$case" "x86_64-windows did not build"; continue
    fi
    linked=$((linked + 1))
    [ -n "${RUN_WINDOWS:-}" ] || continue
    $RUN_WINDOWS "$OUT/$name.exe" 2>&1 < /dev/null | tr -d '\r' >> "$OUT/$name.win"
    cmp -s "$expected" "$OUT/$name.win" || failed "$case" "x86_64-windows output"
done
done
# A function written in C: GRIDE's c90 compiles it for each target, and --with links it.
C="$TOOLCHAIN/bin/c90 -S tests/foreign/stats.c -nologo"
if $C -arch tms6747 -o $OUT/stats6x.s > /dev/null 2>&1 && "$TOOLCHAIN/bin/asm6x" $OUT/stats6x.s -o $OUT/stats6x.obj > /dev/null 2>&1 &&
   ./shalimar.exe --target=tms6747 --toolchain="$TOOLCHAIN" tests/foreign/foreign.shm --with=$OUT/stats6x.obj -o $OUT/foreign.out > $OUT/foreign.c6x 2>/dev/null &&
   "$TOOLCHAIN/bin/sim6747" --run $OUT/foreign.out >> $OUT/foreign.c6x 2>&1 && cmp -s tests/foreign/foreign.expected $OUT/foreign.c6x; then
    ran=$((ran + 1))
else
    failed tests/foreign/foreign.shm "tms6747 --with"
fi
if $C -arch x86_64-windows -masm=masm -o $OUT/statsw.asm > /dev/null 2>&1 && "$TOOLCHAIN/bin/masm" -t x64 $OUT/statsw.asm -o $OUT/statsw.obj > /dev/null 2>&1 &&
   ./shalimar.exe --target=x86_64-windows --toolchain="$TOOLCHAIN" tests/foreign/foreign.shm --with=$OUT/statsw.obj -o $OUT/foreign.exe > /dev/null 2>&1; then
    linked=$((linked + 1))
else
    failed tests/foreign/foreign.shm "x86_64-windows --with"
fi

echo "tms6747: $ran ran correctly in sim6747, $refused refused by the compiler"
echo "x86_64-windows: $linked linked${RUN_WINDOWS:+ and run}"
echo "$fail failed"
[ $fail -eq 0 ]
