#!/bin/bash
set -eu
export PATH=/usr/bin:/bin LC_ALL=C.UTF-8 TERM=xterm-256color
out="$PWD"
work=$(mktemp -d)
cleanup(){
 for p in ${panel:-} ${wm:-} ${server:-}; do kill "$p" 2>/dev/null || true; done
 wait 2>/dev/null || true
 if [[ "$work" =~ ^/tmp/tmp\.[a-zA-Z0-9]+$ ]]; then rm -rf -- "$work"; fi
}
trap cleanup EXIT
cp traycheck.cpp "$work/"
cd "$work"
printf 'QT += widgets\nSOURCES += traycheck.cpp\nTARGET = traycheck\nCONFIG += silent\n' > check.pro
record(){
  export LAB_LINE="$2"
  script -qef -T "$out/$1.time" -O "$out/$1.tty" -c 'stty cols 108 rows 28; printf "\033[1;36m$\033[0m %s\n" "$LAB_LINE"; bash -o pipefail -c "$LAB_LINE"' </dev/null
}
record 10-build 'qmake6 check.pro && make -j2 && file ./traycheck'
export XDG_CONFIG_HOME="$work/config" XDG_CACHE_HOME="$work/cache" XDG_DATA_HOME="$work/data"
mkdir -p "$XDG_CONFIG_HOME" "$XDG_CACHE_HOME" "$XDG_DATA_HOME"
display=:91
test ! -e /tmp/.X91-lock
touch "$work/auth"
xauth -f "$work/auth" add "$display" . "$(mcookie)"
Xephyr "$display" -screen 960x540 -nolisten tcp -auth "$work/auth" -noreset -title 'Lab 1 - Qt tray check' >"$out/xephyr.log" 2>&1 &
server=$!
export DISPLAY=$display XAUTHORITY="$work/auth" QT_QPA_PLATFORM=xcb
unset WAYLAND_DISPLAY SESSION_MANAGER
for i in {1..40}; do if xdpyinfo >/dev/null 2>&1; then break; fi; sleep 0.15; done
kill -0 "$server"
xdpyinfo >/dev/null
openbox --sm-disable >"$out/openbox.log" 2>&1 &
wm=$!
sleep .6
tint2 -c /etc/xdg/tint2/tint2rc >"$out/tint2.log" 2>&1 &
panel=$!
sleep 1
kill -0 "$panel"
record 11-tray 'echo "DISPLAY=$DISPLAY" && timeout 10 ./traycheck -platform xcb'
cp desktop.png "$out/desktop.png"