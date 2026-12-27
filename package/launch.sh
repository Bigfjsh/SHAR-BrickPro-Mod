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
available(){ awk '/MemAvailable:/{print $2}' /proc/meminfo; }
power_ok(){
 p=$(cat /sys/class/power_supply/axp2202-battery/capacity) || return 1
 u=$(cat /sys/class/power_supply/axp2202-usb/online) || return 1
 test "$p" -gt 8 || test "$u" = 1
}
test "$(available)" -gt 350000
power_ok
SCOPE=/tmp/brickpro-kit-simpsons-$$
T=/tmp/tscartoon-$$
GUARD= HOTKEY= WATCH= OWN=
mkdir -m 700 "$SCOPE"
cleanup(){
 for pid in $WATCH $GUARD $HOTKEY; do
  kill -TERM "$pid" 2>/dev/null || :
  wait "$pid" 2>/dev/null || :
 done
 rm -f "$SCOPE/ready"
 rmdir "$SCOPE" 2>/dev/null || :
 if [ "$OWN" = yes ] && [ "$T" = "/tmp/tscartoon-$$" ] && [ ! -L "$T" ]; then
  rm -rf "$T"
 fi
}
trap cleanup EXIT
trap 'exit 143' TERM
trap 'exit 130' INT
mkdir -m 700 "$T"
OWN=yes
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
 if [ "$file" != "$base" ]; then ln -s "$file" "$T/game/"; fi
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
(
 while kill -0 "$GUARD" 2>/dev/null; do
  if ! kill -0 "$HOTKEY" 2>/dev/null || ! test "$(available)" -ge 81920 || ! power_ok; then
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
