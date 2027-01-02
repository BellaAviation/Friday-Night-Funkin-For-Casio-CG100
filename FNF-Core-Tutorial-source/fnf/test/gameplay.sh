#!/usr/bin/env bash
# Run in the SDK root after ./sim.sh fnf. Re-use files across process launches.
set -eu
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
mkdir "$out/storage"
play_script() {
    fnf/build-sim/sim --final-only --files "$out/storage" --out "$out/$1" --keys "$2"
    grep -q 'end: quit' "$out/$1/log.txt"
}
chart=$(sed -n '/^wait:2600/,$p' fnf/test/keys.txt)
play_script perfect "EXE EXE EXE $chart"
grep -q '"Score 11200"' "$out/perfect/log.txt"
grep -q '"32 combo"' "$out/perfect/log.txt"
grep -q 'file_write "FNFTUT.SAV"' "$out/perfect/log.txt"
play_script reload 'EXE EXE BACK BACK BACK'
grep -q '"100%"' "$out/reload/log.txt"
play_script short "EXE EXE EXE ${chart/5:1150/5:180}"
grep -q '"Misses 1"' "$out/short/log.txt"
grep -q '"Score 10840"' "$out/short/log.txt"
! grep -q 'file_write "FNFTUT.SAV"' "$out/short/log.txt" || exit 1
play_script fail 'EXE EXE EXE wait:39000 EXE wait:2100 BACK BACK BACK BACK'
grep -q '"GAME OVER"' "$out/fail/log.txt"
play_script remap 'EXE DOWN EXE EXE RIGHT EXE 7 BACK BACK UP EXE EXE wait:15540 7 BACK BACK BACK BACK'
grep -q '"Score 350"' "$out/remap/log.txt"
echo 'Gameplay tests passed.'
