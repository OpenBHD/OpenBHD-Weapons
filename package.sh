#!/bin/sh
set -eu
out=${1:-dist}
test -s "$out/OpenBHD-Weapons.exe"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$out/OpenBHD-Weapons.exe" INSTALL.txt LICENSE "$work/"
(
    cd "$work"
    zip -q -X -9 OpenBHD-Weapons.zip OpenBHD-Weapons.exe INSTALL.txt LICENSE
    unzip -t OpenBHD-Weapons.zip
)
cp "$work/OpenBHD-Weapons.zip" "$out/"
(cd "$out" && sha256sum OpenBHD-Weapons.zip > SHA256SUMS && sha256sum -c SHA256SUMS)
