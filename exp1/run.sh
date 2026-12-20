#!/bin/bash
set -euo pipefail
export PATH=/usr/bin:/bin LC_ALL=C.UTF-8
base=$(cd -- "$(dirname -- "$0")" && pwd -P)
mode=drive
if [[ $# -gt 0 ]]; then
    [[ $# == 1 && $1 == --verify ]] || { echo 'Usage: bash run.sh [--verify]' >&2; exit 2; }
    mode=verify
fi
mkdir -p "$base/report/runs"
out=$(mktemp -d "$base/report/runs/$(date +%Y%m%d-%H%M%S)-$mode-XXXXXX")
echo "Run: report/runs/${out##*/}"
work=$(mktemp -d)
cleanup(){
    local rc=$?
    trap - EXIT
    for pid in ${panel:-} ${wm:-} ${server:-}; do kill "$pid" 2>/dev/null || true; done
    wait || true
    if [[ "$work" =~ ^/tmp/tmp\.[a-zA-Z0-9]+$ ]]; then rm -rf -- "$work"; fi
    echo "$(date -Is) exit=$rc" >> "$out/timeline.log"
    echo "$rc" > "$out/exit.code"
    if ((rc)); then echo "Run failed. See report/runs/${out##*/}" >&2; fi
    exit "$rc"
}
trap cleanup EXIT
trap 'exit 130' INT TERM
echo "$(date -Is) $mode" > "$out/timeline.log"
for bin in Xephyr xauth mcookie xdpyinfo openbox tint2 qmake6 g++ make script; do
    command -v "$bin" >/dev/null || { echo "Missing $bin" >&2; exit 1; }
done
xdpyinfo >/dev/null || { echo 'Start from a Linux graphical session (WSLg).' >&2; exit 1; }

cd "$base/src"
sha256sum *.cpp *.h coast.pro > "$out/source.sha256"
key=$({ cat "$out/source.sha256"; qmake6 -v; g++ -dumpfullversion; } | sha256sum | cut -c1-20)
build="$HOME/.cache/os-coast/$key"
mkdir -p "$build"
cp -- *.cpp *.h coast.pro "$work/"
cd "$build"
record(){
    export LAB_LINE="$2"
    script -qef -T "$out/$1.time" -O "$out/$1.tty" -c \
        'stty cols 108 rows 28; printf "\033[1;36m$\033[0m %s\n" "$LAB_LINE"; bash -o pipefail -c "{ $LAB_LINE; } 2>&1 | sed -u -E \"s@/home/[^/ ]+@~@g; s@/mnt/[a-z]/[Uu]sers/[^/ ]+@~@g\" " ' </dev/null
}
(
    flock -x 8
    for file in "$work"/*.cpp "$work"/*.h "$work"/coast.pro; do
        cmp -s "$file" "${file##*/}" || cp -- "$file" .
    done
    record 12-build 'qmake6 -v && qmake6 coast.pro && make -j2 && file ./coast'
) 8>build.lock
cp ./coast "$work/"
cd "$work"

for ((n=91; n<180; n++)); do
    if [[ ! -e "/tmp/.X$n-lock" && ! -S "/tmp/.X11-unix/X$n" ]]; then break; fi
done
((n<180)) || exit 1
touch auth
xauth -f "$work/auth" add ":$n" . "$(mcookie)"
Xephyr ":$n" -screen 1120x710 -nolisten tcp -auth "$work/auth" -noreset \
    -title 'Coast Drive | Ubuntu' >"$out/xephyr.log" 2>&1 &
server=$!
export DISPLAY=":$n" XAUTHORITY="$work/auth" QT_QPA_PLATFORM=xcb QT_SCALE_FACTOR=1
export XDG_CONFIG_HOME="$work/config" XDG_CACHE_HOME="$work/cache" XDG_DATA_HOME="$work/data"
unset WAYLAND_DISPLAY SESSION_MANAGER
mkdir -p "$XDG_CONFIG_HOME" "$XDG_CACHE_HOME" "$XDG_DATA_HOME"
for i in {1..60}; do
    kill -0 "$server"
    if xdpyinfo >/dev/null 2>&1; then break; fi
    sleep .1
done
xdpyinfo >/dev/null
openbox --sm-disable >"$out/openbox.log" 2>&1 &
wm=$!
sleep .45
sed -e 's/^panel_items = .*/panel_items = TSC/' \
    -e 's/^panel_size = .*/panel_size = 100% 34/' \
    -e 's/^taskbar_name = .*/taskbar_name = 0/' \
    -e 's/^time2_format = .*/time2_format = /' \
    -e 's/^time1_format = .*/time1_format = %H:%M/' \
    -e 's/^background_color = #000000 60/background_color = #102f3c 100/' \
    /etc/xdg/tint2/tint2rc > panel.rc
tint2 -c "$work/panel.rc" >"$out/tint2.log" 2>&1 &
panel=$!
for i in {1..50}; do
    kill -0 "$panel" "$wm"
    if [[ -f "$out/tint2.log" ]] && grep -q 'systray started' "$out/tint2.log"; then break; fi
    sleep .1
done
sleep .25
echo "$(date -Is) start $DISPLAY" >> "$out/timeline.log"
ln -s "$out" results
if [[ $mode == verify ]]; then
    cp "$base/tests/verify.py" .
    record 13-check 'python3 -u verify.py'
else
    record 13-drive './coast results/drive.csv'
fi
