#!/bin/sh
set -eu
cd "$(dirname "$0")"
compiler="$(printenv ZIG || echo zig)"

trap 'rm -f app.res' EXIT
"$compiler" rc /fo app.res nexo.rc
"$compiler" cc -target x86_64-windows-gnu -std=c11 -DUNICODE -D_UNICODE -Wall -Wextra -Werror -Os -s -municode -Wl,--subsystem,windows src/main.c src/model.c src/ui.c src/session.c src/fluxo.c src/painel.c src/controles.c ../profile.c ../diagnostic.c app.res -luser32 -lgdi32 -lgdiplus -lshlwapi -lole32 -lshell32 -lbcrypt -lcomdlg32 -ldwmapi -luuid -ldxgi -ldxguid -o ../NEXO.exe
