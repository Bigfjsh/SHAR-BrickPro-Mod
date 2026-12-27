#!/bin/sh
set -eu
test -n "$BRICK_PORT_SCOPE"
i=0
while [ ! -f "$BRICK_PORT_SCOPE/ready" ]; do
 i=$((i+1)); test "$i" -lt 40
 sleep 0.1
done
cd "$SHAR_WORK"
test "$(pwd -P)" = "$SHAR_WORK"
export LD_PRELOAD="$(dirname "$SHAR_WORK")/render.so"
exec "$2"
