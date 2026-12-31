#!/bin/sh
set -eu
: "${WINEPREFIX:?Choose a disposable Wine prefix}"
exe="${1:-dist}/OpenBHD-Weapons.exe"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all \
    tests/conversion.cpp -o "$work/conversion"
(
    cd "$work"
    truncate -s 1048576 unused.bin
    BHD_FINISH_ATLAS=unused.bin ./conversion
)
x86_64-w64-mingw32-objdump -p "$exe" > "$work/imports"
grep -q DYNAMIC_BASE "$work/imports"
grep -q NX_COMPAT "$work/imports"
if grep -Ei 'DLL Name: (libgcc|libstdc|libwinpthread|libssp)' "$work/imports"; then exit 1; fi
python3 -B - "$exe" <<'PY'
import collections, pathlib, re, sys
sys.path.insert(0, 'src')
from verify import IRONS, OPTICS
catalog = pathlib.Path('src/catalog.inc').read_text()
names = re.findall(r'\{"[^"]+", "([^"]+)", "[0-9a-f]{64}"\}', catalog)
counts = collections.Counter(pathlib.Path(name).suffix for name in names)
assert counts == {'.3di': 56, '.dds': 43, '.bad': 31}
assert set(IRONS).union(OPTICS).issubset(names)
assert b'Direct3DCreate8\0' in pathlib.Path(sys.argv[1]).read_bytes()
PY
wine "$exe" --help | grep -q GAME_DIRECTORY
printf 'wrong version' > "$work/dfbhd.exe"
target=$(winepath -w "$work")
if wine "$exe" "$target" "$target\Output" >"$work/log" 2>&1; then exit 1; fi
grep -q 'Team Sabre 1.4.0.20' "$work/log"
test ! -e "$work/Output"
test "$(cat "$work/dfbhd.exe")" = "wrong version"
