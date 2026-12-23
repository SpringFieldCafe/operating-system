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
