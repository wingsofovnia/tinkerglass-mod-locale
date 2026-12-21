#!/usr/bin/env bash
# Dump the stock UI's strings from the connected goggles: build the dumper, run
# the stock UI once with it preloaded, pull the result, put everything back.
#
# Usage: ./dump.sh [output-dir]     (default: ./out)
set -euo pipefail

command -v tg >/dev/null 2>&1 || { echo "ew-dump: tg not found: npm i -g tinkerglass" >&2; exit 1; }
command -v adb >/dev/null 2>&1 || { echo "ew-dump: adb not found: install Android platform-tools" >&2; exit 1; }

readonly REMOTE_DIR=/data/dji/ew_dump          # OUT_DIR in ew_dump.c
readonly REMOTE_LIB=/data/local/tmp/ew_dump.so
readonly REMOTE_PID=/data/local/tmp/ew_dump.pid

log() { echo "ew-dump: $*" >&2; }
die() { echo "ew-dump: $*" >&2; exit 1; }

# Where tg looks for the NDK (host/cli/src/build.ts findNdk), plus Homebrew's.
find_ndk() {
  local d base v
  for d in "${ANDROID_NDK_HOME:-}" "${ANDROID_NDK_LATEST_HOME:-}" "${ANDROID_NDK_ROOT:-}"; do
    if [ -n "$d" ] && [ -d "$d" ]; then echo "$d"; return; fi
  done
  for base in "$HOME/Android/Sdk/ndk" "$HOME/Library/Android/sdk/ndk"; do
    [ -d "$base" ] || continue
    v=$(ls "$base" | grep -E '^[0-9]+\.' | sort -t. -k1,1n -k2,2n -k3,3n | tail -1 || true)
    if [ -n "$v" ] && [ "${v%%.*}" -ge 25 ]; then echo "$base/$v"; return; fi
  done
  if [ -d /opt/homebrew/share/android-ndk ]; then echo /opt/homebrew/share/android-ndk; fi
}

# build <source> <library>: compile when the library is missing or older than the source.
build() {
  local src=$1 lib=$2 ndk host
  if [ -f "$lib" ] && [ ! "$src" -nt "$lib" ]; then return; fi
  ndk=$(find_ndk)
  [ -n "$ndk" ] || die "no Android NDK r25+ found (set ANDROID_NDK_HOME)"
  case "$(uname -s)" in Darwin) host=darwin-x86_64 ;; *) host=linux-x86_64 ;; esac
  mkdir -p "$(dirname "$lib")"
  "$ndk/toolchains/llvm/prebuilt/$host/bin/clang" --target=aarch64-linux-android28 \
    -shared -fPIC -O2 -o "$lib" "$src" -ldl
  log "built $lib"
}

# Root ADB; tg adb turns it on (over DUML) when it is off.
connect() {
  if ! adb get-state >/dev/null 2>&1; then
    log "turning on ADB (tg adb)"
    tg adb >&2
    adb wait-for-device
  fi
  [ "$(adb shell -n id -u)" = 0 ] || die "ADB is not root (tg adb)"
}

# Stop a running tinkerglass session; prints 1 when one was stopped, else 0.
stop_tinkerglass() {
  # tg's own status, not pidof: under enforcing the ADB shell cannot see other domains' processes
  local status
  status=$(tg status --json 2>/dev/null) || true
  case $status in *'"session":{"running":true'*) ;; *) echo 0; return ;; esac
  log "stopping the tinkerglass session (it starts again at the end)"
  tg stop >&2
  echo 1
}

# Stop init's stock UI, and a dumper UI left by an interrupted run: two UIs fight over the display.
stop_ui() {
  local i
  adb shell -n "[ -f $REMOTE_PID ] && kill \$(cat $REMOTE_PID) 2>/dev/null; rm -f $REMOTE_PID"
  adb shell -n 'setprop dji.glasses_service 0'
  for i in $(seq 1 30); do
    [ "$(adb shell -n getprop init.svc.dji_glasses)" = stopped ] && return
    sleep 1
  done
  die "the stock UI did not stop; restart the goggles and try again"
}

# restore <tinkerglass was stopped: 0|1>: our UI off, files gone, stock UI (and session) back.
restore() {
  local tg_stopped=$1
  set +e
  adb shell -n "[ -f $REMOTE_PID ] && kill \$(cat $REMOTE_PID) 2>/dev/null; rm -rf $REMOTE_PID $REMOTE_LIB $REMOTE_DIR"
  adb shell -n 'setprop dji.glasses_service 1'
  if [ "$tg_stopped" = 1 ]; then log "starting the tinkerglass session again"; tg start; fi
}

# done_yet: whether the dumper has written its last file.
done_yet() {
  [ "$(adb shell -n "[ -f $REMOTE_DIR/device.txt ] && echo yes")" = yes ]
}

# dump <library> <output dir>: run the UI once with the dumper and pull what it wrote.
# Started from the root ADB shell, the UI runs in the su domain, which may load
# code from /data, under enforcing too.
dump() {
  local lib=$1 out=$2 i
  adb shell -n "rm -rf $REMOTE_DIR"
  adb push "$lib" "$REMOTE_LIB" >/dev/null
  # $$ before exec is dji_glasses' own pid.
  adb shell -n "setsid sh -c 'echo \$\$ > $REMOTE_PID
    exec env LD_PRELOAD=$REMOTE_LIB /system/bin/dji_glasses -g -f' >/dev/null 2>&1 &"
  log "dumping (the UI restarts; up to 2 minutes)…"
  for i in $(seq 1 60); do
    done_yet && break
    sleep 2
  done
  done_yet || die "no dump: the dumper did not run"
  rm -rf "$out"
  mkdir -p "$out"
  adb pull "$REMOTE_DIR/." "$out/" >/dev/null
  cat "$out/device.txt"
  log "wrote $out"
}

here=$(cd "$(dirname "$0")" && pwd)
out=${1:-$here/out}
build "$here/ew_dump.c" "$here/build/ew_dump.so"
connect
tg_stopped=$(stop_tinkerglass)
trap "restore $tg_stopped" EXIT
stop_ui
dump "$here/build/ew_dump.so" "$out"
