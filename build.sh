#!/bin/sh
set -eu
root=$(CDPATH='' cd -- "$(dirname "$0")" && pwd)
src="$root/src"
out=$(realpath -m "${1:-dist}")
mkdir -p "$out"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
flags="-std=c++17 -O2 -Wall -Wextra -Werror -fstack-protector-strong -static -s -Wl,--dynamicbase,--nxcompat,--no-insert-timestamp"
"${CXX32:-i686-w64-mingw32-g++}" $flags -shared "$src/renderer/render.cpp" "$src/renderer/bopt.def" \
    -o bopt.dll -ld3d8 -Wl,--kill-at
python3 -B "$src/finishes.py"
printf '103 RCDATA "bopt.dll"\n104 RCDATA "finishes.bin"\n' > resources.rc
x86_64-w64-mingw32-windres resources.rc -O coff -o resources.o
"${CXX64:-x86_64-w64-mingw32-g++}" $flags -municode -DUNICODE -D_UNICODE -Wl,--high-entropy-va \
    "$src/main.cpp" resources.o -o OpenBHD-Weapons.exe -lbcrypt -lshell32 -lole32 -lgdi32
cp OpenBHD-Weapons.exe "$out/"
