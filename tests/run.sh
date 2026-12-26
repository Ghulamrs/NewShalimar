#!/bin/sh
# run.sh - 2026-12-23 - G. R. Akhtar
# Every case must draw its recorded diagnostics (<name>.check) and be refused
# exactly when they hold an error; a sound case must then print <name>.expected.
# An example has no .check: it must draw no diagnostics at all.
# The stack is set to the usual 8 MB, so that tests/load/stack_full does not depend on who starts this: GNU Make 3.81 raises the limit.
cd "$(dirname "$0")/.."
ulimit -s 8192 2> /dev/null
mkdir -p tests/out
pass=0; fail=0
failed() { fail=$((fail + 1)); echo "FAIL $1 ($2)"; }

# The compiler's own source uses neither new nor delete.
if grep -rnE '(^|[^[:alnum:]_"])(new|delete)[[:space:]]+[[:alnum:]_(]' shalimar --include='*.cpp' --include='*.h' | grep -v '^[^:]*:[0-9]*: *//'; then
    failed shalimar "new or delete in the source"
fi

for case in tests/cases/*.shm tests/load/*.shm examples/*.shm; do
    name=$(basename "$case" .shm)
    check="${case%.shm}.check"
    [ -f "$check" ] || check=/dev/null
    expected="${case%.shm}.expected"
    out="tests/out/$name"

    if grep -q -e ': error: ' -e '^Error: ' "$check"; then verdict=1; else verdict=0; fi
    ./shalimar.exe --check "$case" > "$out.actual" 2>/dev/null
    if [ $? -ne $verdict ] || ! cmp -s "$check" "$out.actual"; then failed "$case" "diagnostics"; continue; fi
    if [ $verdict -eq 1 ] || [ ! -f "$expected" ]; then pass=$((pass + 1)); continue; fi

    rm -f "$out"
    if ! ./shalimar.exe "$case" -o "$out" > "$out.actual" 2>/dev/null; then failed "$case" "did not build"; continue; fi
    "$out" >> "$out.actual" 2>&1 < /dev/null
    if cmp -s "$expected" "$out.actual"; then pass=$((pass + 1)); else failed "$case" "output"; fi
done
# A function written in C, declared with uses <...> = name(...) and linked with --with.
if ${CC:-cc} -c tests/foreign/stats.c -o tests/out/stats.o 2>/dev/null &&
   ./shalimar.exe tests/foreign/foreign.shm --with=tests/out/stats.o -o tests/out/foreign > tests/out/foreign.actual 2>/dev/null &&
   tests/out/foreign >> tests/out/foreign.actual 2>&1 && cmp -s tests/foreign/foreign.expected tests/out/foreign.actual; then
    pass=$((pass + 1))
else
    failed tests/foreign/foreign.shm "--with"
fi

echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
