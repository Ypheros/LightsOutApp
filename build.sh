#!/bin/sh
# Builds lightsout.exe and lightsout-setup.exe on Linux.
# Needs: gcc-mingw-w64-x86-64 and nsis.
set -e
cd "$(dirname "$0")"
res=$(mktemp)
trap 'rm -f "$res"' EXIT
x86_64-w64-mingw32-windres lightsout.rc -O coff -o "$res"
x86_64-w64-mingw32-gcc -Os -s -Wall -Wextra -municode -mwindows \
    lightsout.c -x none "$res" -o lightsout.exe -lole32 -luuid -lshell32 -ladvapi32
makensis -V2 installer.nsi
