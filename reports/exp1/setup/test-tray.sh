#!/bin/bash
set -eu
export PATH=/usr/bin:/bin LC_ALL=C.UTF-8 TERM=xterm-256color
out="$PWD"
work=$(mktemp -d)
cleanup(){
