#!/usr/bin/env bash
# Run from the SDK root after ./sim.sh fnf
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/storage"
sim=fnf/build-sim/sim
"$sim" --out "$tmp/first" --files "$tmp/storage" --keys 'OK DOWN OK OK DOWN EXE 2 RIGHT EXE PGDOWN BACK BACK BACK BACK'
"$sim" --out "$tmp/second" --files "$tmp/storage" --keys 'EXE 2 OK OK AC OK BACK BACK UP EXE AC 4+5+6+MUL BACK BACK BACK'
"$sim" --out "$tmp/third" --files "$tmp/storage" --keys 'EXE DOWN EXE EXE BACK BACK BACK BACK'
# The new DOWN key reaches Options and both columns survive relaunch.
cmp "$tmp/first/02-DOWN.png" "$tmp/second/02-2.png"
grep -q 'PAGE DOWN' "$tmp/second/log.txt"
# After reset the entire grid matches the first launch.
cmp "$tmp/first/04-OK.png" "$tmp/third/04-EXE.png"
