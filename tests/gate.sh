#!/bin/sh
# gate.sh - 2026-12-23 - G. R. Akhtar
# The whole gate, in order; it stops at the first step that fails.
#   sh tests/gate.sh <RTS6x folder> [toolchain folder]
# Without a toolchain folder the steps that need GRIDE's tools are left out, and said to be.
cd "$(dirname "$0")/.."
RTS6X=${1:?name the RTS6x folder, toolchain/TI/RTS6x in GRIDE}
TOOLCHAIN=${2:-}
step() { echo; echo "== $1"; }
stop() { echo; echo "GATE FAILED at: $1"; exit 1; }

step "1. ISO C++14 build"
make clean > /dev/null
make RTS6X="$RTS6X" > build.log 2>&1 || { tail -20 build.log; stop "the build"; }
rm -f build.log
echo "built with ${CXX:-g++} -std=c++14 -pedantic -Wall -Wextra -Wshadow -Werror"

if command -v clang++ > /dev/null 2>&1; then
    step "2. the same sources through clang"
    includes=$(find shalimar -type d | sed 's/^/-I/' | tr '\n' ' ')
    clang++ -std=c++14 -pedantic -Wall -Wextra -Wshadow -Werror -fsyntax-only $includes $(find shalimar -name '*.cpp') || stop "clang"
    echo "clean"
fi

python3 tests/layers.py || stop "the parts and what they include"

step "3. x86_64-linux: diagnostics, then every sound program built and run"
sh tests/run.sh || stop "the Linux suite"
python3 tests/driver.py ./shalimar.exe || stop "the command line"
python3 tests/sizes.py ./shalimar.exe || stop "the code generated is not what was recorded"
python3 tests/debug.py ./shalimar.exe ${TOOLCHAIN:+"$TOOLCHAIN"} || stop "the debuggers"
python3 tests/stack.py ./shalimar.exe ${TOOLCHAIN:+"$TOOLCHAIN"} || stop "the stack"

if [ -z "$TOOLCHAIN" ]; then
    echo; echo "GATE PASSED as far as it went: no toolchain folder was given, so the C6747 and Windows steps were not run"
    exit 0
fi

step "4. tms6747 through asm6x, lnk6x and sim6747; x86_64-windows through masm and link"
TOOLCHAIN="$TOOLCHAIN" sh tests/gride.sh || stop "the GRIDE suite"
TOOLCHAIN="$TOOLCHAIN" python3 tests/files.py . || stop "the user's files"

step "5. the compiler itself, built for Windows by GRIDE's cpp11, masm and link"
sh tools/build-windows.sh "$TOOLCHAIN" build/windows || stop "the Windows build of the compiler"

echo; echo "GATE PASSED"
