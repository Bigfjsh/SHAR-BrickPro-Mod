#!/bin/sh
set -eu
test ! -L "$0"
SELF=$(readlink -f "$0")
APP=$(dirname "$SELF")
test "$(dirname "$APP")" = /mnt/SDCARD/Ports
cd "$APP"
test "$(pwd -P)" = "$APP"
for item in game runtime mod userdata; do test ! -L "$item"; done
test -d game/art && test -d game/scripts || exit 65
test -f game/art/missions/level07/UFO.p3d
test "$(sha256sum < "$SELF" | cut -d' ' -f1)" = "$(cat mod/launcher.sha256)"
sha256sum -c mod/files.sha256 >/dev/null
# Resolve a renamed native executable by size and content. BusyBox on some
# StockOS builds lacks the stat applet.
GAME=
for path in "$APP/runtime/hitandrun" "$APP"/runtime/* "$APP"/*; do
 test -f "$path" && test -x "$path" && test ! -L "$path" || continue
 test "$(LC_ALL=C ls -lnL "$path" | awk 'NR==1{print $5}')" = 76514928 || continue
 test "$(sha256sum < "$path" | cut -d' ' -f1)" = 8c69df751684909f24184c0d285b3248e727ce453e1a01792bf25516300449c2 || continue
 GAME=$path
 break
done
test -n "$GAME"
if [ "$#" -eq 1 ] && [ "$1" = --verify-only ]; then echo TSCARTOON_CORE_OK; exit 0; fi
test "$#" -eq 0
test -z "$(pidof MainUI hitandrun || :)"
unset BRICK_PORT_SCOPE LD_PRELOAD SDL_DYNAMIC_API SDL_GAMECONTROLLERCONFIG
unset SDL_AUDIODRIVER SDL_AUDIO_DRIVER AUDIODEV BOX64_LD_PRELOAD
mkdir -p userdata/.config userdata/.local/share userdata/.cache
export HOME="$APP/userdata" XDG_CONFIG_HOME="$APP/userdata/.config"
export XDG_DATA_HOME="$APP/userdata/.local/share" XDG_CACHE_HOME="$APP/userdata/.cache"
export LD_LIBRARY_PATH="$APP/runtime/lib:/usr/trimui/lib:/usr/lib:/lib"
export SDL_VIDEODRIVER=mali SDL_VIDEO_EGL_DRIVER=libEGL.so SDL_VIDEO_GL_DRIVER=libGLESv2.so
# No fork, subprocess or telemetry for each safety check.
safe_to_run(){
 reason="battery status unavailable"
 read -r pct </sys/class/power_supply/axp2202-battery/capacity || return 1
 reason="USB status unavailable"
 read -r usb </sys/class/power_supply/axp2202-usb/online || return 1
 if [ "$pct" -le 8 ] && [ "$usb" != 1 ]; then
  reason="low battery $pct%"
  return 1
 fi
 reason="memory status unavailable"
 while read -r field kb rest; do
  if [ "$field" = MemAvailable: ]; then
   if [ "$kb" -ge "$1" ]; then return 0; fi
   reason="low RAM $kb kB"
   return 1
  fi
 done </proc/meminfo
 return 1
}

# Only the active port's numeric slots are staged. Never replace a good
# save with a short copy or follow links from the temporary game view.
restore_slots(){
 for slot in "$SAVES"/Save[0-9]; do
  if [ -L "$slot" ]; then return 1; fi
  if [ ! -f "$slot" ]; then continue; fi
  file="$T/game/${slot##*/}"
  [ ! -e "$file" ] && [ ! -L "$file" ] || return 1
  cp "$slot" "$file" && cmp -s "$slot" "$file" || return 1
 done
}
store_slots(){
 for file in "$T"/game/Save[0-9]; do
  if [ ! -f "$file" ] || [ -L "$file" ]; then continue; fi
  slot="$SAVES/${file##*/}"
  [ ! -L "$slot" ] && [ ! -d "$slot" ] && [ -s "$file" ] || return 1
  if cmp -s "$slot" "$file"; then continue; fi
  pending="$slot.pending"
  [ ! -L "$pending" ] && [ ! -d "$pending" ] || return 1
  cp "$file" "$pending" && cmp -s "$pending" "$file" &&
   mv -f "$pending" "$slot" || return 1
 done
}

# The reader sleeps on a pipe. Log at most 64 KiB in RAM, with no SD writes.
filter_errors(){
 LC_ALL=C awk '
 {
  s=tolower($0)
  if (s ~ /^hotkey start[+]select sigterm/) {quit=1; next}
  if (quit && s == "stop_guard: hotkey watcher stopped") next
  if (s ~ /crash handler installed|^hotkey watching/) next
  if (s ~ /error|failed|failure|fatal|assert|panic|exception|sigsegv|sigabrt|sigbus|segmentation|signal [0-9]|backtrace|broken pipe|stop_guard|unable|permission denied|not found|no such file|cannot|timeout|unavailable|incomplete|missing|invalid|corrupt|bad header|^\[crash\]/) {
   line=substr($0,1,1024)
   if (bytes+length(line)+1<=65536) {
    print line
    fflush()
    bytes+=length(line)+1
   }
  }
 }'
}
SCOPE=/tmp/brickpro-kit-simpsons-$$
T=/tmp/tscartoon-$$
GUARD= HOTKEY= WATCH= OWN= STARTED=
mkdir -m 700 "$SCOPE"
cleanup(){
 rc=$?
 case "$rc" in 0|143) :;; *) echo "ERROR launcher exit $rc" >&2;; esac
 for pid in $WATCH $GUARD $HOTKEY; do
  kill -TERM "$pid" 2>/dev/null || :
  wait "$pid" 2>/dev/null || :
 done
 rm -f "$SCOPE/ready"
 rmdir "$SCOPE" 2>/dev/null || :
 if [ "$OWN" = yes ] && [ "$T" = "/tmp/tscartoon-$$" ] && [ ! -L "$T" ]; then
  if [ "$STARTED" = yes ]; then
   case "$rc" in
    0|143) if ! store_slots; then echo "ERROR save sync failed, retained $T" >&2; return; fi;;
    *) echo "ERROR abnormal exit, retained $T for recovery" >&2; return;;
   esac
  fi
  rm -rf "$T"
 fi
}
trap cleanup EXIT
trap 'exit 143' TERM
trap 'exit 130' INT
mkdir -m 700 "$T"
OWN=yes
LOG=/tmp/tscartoon-errors.log
test ! -L "$LOG" && test ! -d "$LOG" || exit 1
mkfifo -m 600 "$T/errors"
filter_errors <"$T/errors" >"$LOG" &
exec >"$T/errors" 2>&1
rm -f "$T/errors"
if ! safe_to_run 350001; then echo "STOP_GUARD: $reason" >&2; exit 1; fi
SAVES="$HOME/files"
test ! -L "$SAVES"
mkdir -p "$SAVES"
mkdir -p "$T/game" "$T/art/missions/level07"
export SHAR_WORK="$T/game"
cp mod/post.frag mod/render.so mod/run.sh "$T/"
chmod 755 "$T/run.sh"
base="$APP/game/art"
for d in "" /missions /missions/level07; do
 for file in "$base$d"/*; do
  case "$file" in "$base/missions"|"$base/missions/level07") continue;; esac
  ln -s "$file" "$T/art$d/"
 done
done
ln -s "$base/missions/level07/UFO.p3d" "$T/art/missions/level07/ufo.p3d"
ln -s "$base/cars" "$T/art/CARS"
ln -s "$T/art" "$T/game/art"
ln -s "$T/art" "$T/game/ART"
for file in "$APP"/game/*; do
 case "$file" in "$base"|"$APP"/game/Save[0-9]) continue;; esac
 ln -s "$file" "$T/game/"
done
restore_slots
# Warm a small set of boot resources once before asynchronous loading.
front="$T/game/art/frontend"
for boot in "$front/dynaload/images/license/licensePC.p3d" \
 "$front/scrooby/bootup.p3d" "$front/scrooby/backend.p3d" \
 "$front/scrooby/language.p3d" "$front/scrooby/resource/txtbible/srr2.p3d"; do
 if [ -f "$boot" ]; then cat "$boot" >/dev/null; fi
done
"$APP/runtime/scope-guard" "$SCOPE" 0 "$T/run.sh" "$APP" "$GAME" &
GUARD=$!
i=0
while ! grep -q scope-guard "/proc/$GUARD/cmdline" 2>/dev/null; do
 kill -0 "$GUARD"
 i=$((i+1)); test "$i" -lt 30
 sleep 0.1
done
"$APP/runtime/hotkey-watch" "$GUARD" "$SCOPE" "$SCOPE/ready" &
HOTKEY=$!
STARTED=yes
(
 while kill -0 "$GUARD" 2>/dev/null; do
  reason="hotkey watcher stopped"
  if ! kill -0 "$HOTKEY" 2>/dev/null || ! safe_to_run 81920; then
   echo "STOP_GUARD: $reason" >&2
   kill -TERM "$GUARD" || :
   break
  fi
  sleep 2
 done
) &
WATCH=$!
set +e
wait "$GUARD"
rc=$?
GUARD=
exit "$rc"
