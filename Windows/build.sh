#!/bin/sh
set -eu
cd "$(dirname "$0")"
x86_64-w64-mingw32-windres app.rc -O coff -o app.o
x86_64-w64-mingw32-g++-posix -std=c++17 -Os -s -static -municode -DUNICODE -D_UNICODE -mwindows -Wl,--nxcompat,--dynamicbase,--high-entropy-va main.cpp app.o -o "Living Worlds.exe" -lgdiplus -ldwmapi -lole32 -luuid -lwtsapi32 -lmfuuid -lshlwapi -lbcrypt -lcomdlg32
