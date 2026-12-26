#!/bin/sh
# gride-toolchain.sh - 2026-12-23 - G. R. Akhtar
# Builds GRIDE's toolchain from its sources into a folder shalimar can use
# as --toolchain: sh tools/gride-toolchain.sh <GRIDE folder> <output folder>
#
#   <out>/bin                  cpp11 c90 masm link asm6x lnk6x ar6x sim6747 vm6747
#   <out>/include              cpp11's and c90's headers
#   <out>/lib/tms6747          rts6x.lib, shmrt6x.lib, shmrt6xd.lib, and shmrt/ (the runtime's assembly, for vm6747)
#   <out>/lib/x86_64-windows   grtstart grtcompat grtcxx grtc grtwin kernel32 shmrt shmrtd (.lib)
#
# The steps are those of GRIDE's own build (toolchain/msbuild/Toolchain.targets),
# with the host's C++ compiler in place of Visual Studio's.
set -e
GRIDE=$(cd "${1:?name the GRIDE folder}" && pwd)
mkdir -p "${2:?name the output folder}"
OUT=$(cd "$2" && pwd)
HERE=$(cd "$(dirname "$0")/.." && pwd)
SELF="$HERE/tools/gride-toolchain.sh"
TC="$GRIDE/toolchain"
WORK="$OUT/work"
JOBS=${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)}
CXX=${CXX:-g++}

# ---- one file, called back by xargs ----
if [ "$3" = host-object ]; then
    $CXX -std=c++17 -O1 -w $5 -c "$4" -o "$6/o_$(echo "$4" | tr '/+.' '___').o"
    exit
fi
if [ "$3" = c6x-object ]; then        # <source> <flags> <object folder>
    stem=$(basename "$4" .cpp)
    "$OUT/bin/cpp11" -S -arch tms6747 -nologo $5 "$4" -o "$6/$stem.s"
    "$OUT/bin/asm6x" "$6/$stem.s" -o "$6/$stem.obj"
    exit
fi
if [ "$3" = windows-object ]; then    # <source> <flags> <object folder>
    stem=$(basename "${4%.*}")_$(echo "$4" | cksum | cut -d' ' -f1)
    case "$4" in
        *.asm) assembly=$4 ;;
        *.c)   assembly="$6/$stem.asm"; "$OUT/bin/c90"   -S "$4" -o "$assembly" -arch x86_64-windows -masm=masm -nologo $5 ;;
        *)     assembly="$6/$stem.asm"; "$OUT/bin/cpp11" -S "$4" -o "$assembly" -arch x86_64-windows -masm=masm -nologo $5 ;;
    esac
    "$OUT/bin/masm" -t x64 "$assembly" -o "$6/$stem.obj"
    exit
fi

each() { xargs -P "$JOBS" -I{} sh "$SELF" "$GRIDE" "$OUT" "$@"; }

# ---- the programs ----
program() {    # <name> <include flags> <sources...>
    name=$1; flags=$2; shift 2
    echo "building $name"
    rm -rf "$WORK/$name"; mkdir -p "$WORK/$name" "$OUT/bin"
    printf '%s\n' "$@" | each host-object {} "$flags" "$WORK/$name"
    $CXX -o "$OUT/bin/$name" "$WORK/$name"/*.o
}
sources() { find "$@" -name '*.cpp'; }

cd "$TC"
CPP11=Compilers/C++Optimize
C90=Compilers/Compiler-Ci
program cpp11   "-I$CPP11/src -Iinclude" $(sources $CPP11/src)
program c90     "-I$C90/src -I$CPP11/src -Iinclude" $(sources $C90/src) $CPP11/src/optimizer/C6xSched.cpp $CPP11/src/optimizer/C6xPipe.cpp
program masm    "-IWindows/MASM/src -Iinclude" $(sources Windows/MASM/src)
program link    "-IWindows/LINK/src -Iinclude" $(sources Windows/LINK/src)
program asm6x   "-ITI/ASM6x/src -Iinclude" $(sources TI/ASM6x/src)
program lnk6x   "-ITI/LNK6x/src -Iinclude" $(sources TI/LNK6x/src)
program sim6747 "-ITI/SIM6747/src -Iinclude -I../common/debug" $(sources TI/SIM6747/src) ../common/debug/Expr.cpp
program vm6747  "-ITI/VM6747/src -Iinclude -I../common/debug" $(sources TI/VM6747/src) ../common/debug/Expr.cpp
echo "building ar6x"
$CXX -std=c++17 -O1 -w TI/RTS6x/tools/ar6x/ar6x.cpp -o "$OUT/bin/ar6x"

# The compilers look for their headers beside themselves or one folder up.
mkdir -p "$OUT/include"
ln -sfn "$TC/$CPP11/include" "$OUT/include/c++"
ln -sfn "$TC/include/c" "$OUT/include/c"
ln -sfn "$TC/include/win" "$OUT/include/win"

# ---- the C6747's libraries ----
RTS="$TC/TI/RTS6x/src"
RUNTIME="$HERE/runtime"
C6X="$OUT/lib/tms6747"
mkdir -p "$C6X"

echo "building rts6x.lib"
rm -rf "$WORK/rts6x"; : > "$WORK/rts6x.members"
for folder in "$RTS"/*/; do
    name=$(basename "$folder")
    mkdir -p "$WORK/rts6x/$name"
    ls "$folder"*.cpp 2>/dev/null | each c6x-object {} "-O2 -DNDEBUG=1 -I$RTS/internal" "$WORK/rts6x/$name"
    for assembly in "$folder"*.s; do
        [ -f "$assembly" ] && "$OUT/bin/asm6x" "$assembly" -o "$WORK/rts6x/$name/$(basename "$assembly" .s).obj"
    done
    case $name in eh-none|internal) continue ;; esac
    for source in $(ls "$folder"*.cpp "$folder"*.s 2>/dev/null | sort); do
        stem=$(basename "${source%.*}")
        case $stem in *-reference) ;; *) echo "$WORK/rts6x/$name/$stem.obj" >> "$WORK/rts6x.members" ;; esac
    done
done
rm -f "$C6X/rts6x.lib"
"$OUT/bin/ar6x" -r "$C6X/rts6x.lib" "@$WORK/rts6x.members"

shalimar_runtime() {
    ls "$RUNTIME"/Failure.cpp "$RUNTIME"/Numbers.cpp "$RUNTIME"/Array.cpp "$RUNTIME"/Console.cpp "$RUNTIME"/Runtime.cpp \
       "$RUNTIME"/Borrow.cpp "$RUNTIME"/Bridge.cpp "$RUNTIME"/wrappers/*.cpp
}
# For --debug: the same, and the part that stops at a line.
STOPPING="-O0 -g -DSHM_DEBUG=1"

c6x_runtime() {    # <name> <flags>, the sources on standard input
    echo "building $1.lib"
    rm -rf "$WORK/$1"; mkdir -p "$WORK/$1"
    each c6x-object {} "$2" "$WORK/$1"
    ls "$WORK/$1"/*.obj > "$WORK/$1.members"
    rm -f "$C6X/$1.lib"
    "$OUT/bin/ar6x" -r "$C6X/$1.lib" "@$WORK/$1.members"
}
shalimar_runtime | c6x_runtime shmrt6x "-O2"
{ shalimar_runtime; ls "$RUNTIME/Debug.cpp"; } | c6x_runtime shmrt6xd "$STOPPING"
rm -rf "$C6X/shmrt"; mkdir -p "$C6X/shmrt"
cp "$WORK/shmrt6x"/*.s "$C6X/shmrt/"
"$OUT/bin/cpp11" -S -arch tms6747 -nologo -O2 -DSHM_UNLINKED=1 "$RUNTIME/Runtime.cpp" -o "$C6X/shmrt/Runtime.s"

# ---- the Windows libraries ----
RT="$TC/Windows/RT"
WIN="$OUT/lib/x86_64-windows"
mkdir -p "$WIN"

listed() {    # the files a .sources list names: a file, a folder's *.cpp, or -file to take one back
    awk -v root="$RTS/" '
        /^[ \t]*(#|$)/ { next }
        { line = $0; gsub(/^[ \t]+|[ \t\r]+$/, "", line); gsub(/\\/, "/", line)
          if (substr(line, 1, 1) == "-") { sub(/^-[ \t]*/, "", line); print "-" root line } else print "+" root line }' "$1" |
    while read -r entry; do
        sign=$(printf %.1s "$entry"); path=${entry#?}
        case $path in *\**) files=$(ls $path 2>/dev/null | sort -f) ;; *) files=$path ;; esac
        for file in $files; do echo "$sign$file"; done
    done | awk '{ sign = substr($0, 1, 1); file = substr($0, 2)
                  if (sign == "-") gone[tolower(file)] = 1; else if (!(file in seen)) { seen[file] = 1; order[++n] = file } }
                END { for (i = 1; i <= n; i++) if (!(tolower(order[i]) in gone)) print order[i] }'
}
under() { find "$@" \( -name '*.c' -o -name '*.cpp' -o -name '*.asm' \) | grep -v '/internal/' | sort; }

library() {    # <name> <flags>, the sources on standard input
    echo "building $1.lib"
    rm -rf "$WORK/$1"; mkdir -p "$WORK/$1"
    each windows-object {} "$2" "$WORK/$1"
    ls "$WORK/$1"/*.obj > "$WORK/$1.members"
    rm -f "$WIN/$1.lib"
    "$OUT/bin/link" /LIB "/OUT:$WIN/$1.lib" "@$WORK/$1.members"
}
GRT="-O2 -g -DNDEBUG=1 -I$RT/internal -I$RTS"
under "$RT/start"  | library grtstart  "$GRT"
under "$RT/compat" | library grtcompat "$GRT"
{ listed "$RT/rts6x-cxx.sources"; under "$RT/cxx"; } | library grtcxx "$GRT"
{ listed "$RT/rts6x-c.sources";   under "$RT/c";   } | library grtc   "$GRT"
under "$RT/win"    | library grtwin    "$GRT"
"$OUT/bin/link" /LIB "/DEF:$RT/kernel32.def" "/OUT:$WIN/kernel32.lib"
shalimar_runtime | library shmrt "-O2 -g -I$RUNTIME"
{ shalimar_runtime; ls "$RUNTIME/Debug.cpp"; } | library shmrtd "$STOPPING -I$RUNTIME"

rm -rf "$WORK"
echo "GRIDE's toolchain is in $OUT"
