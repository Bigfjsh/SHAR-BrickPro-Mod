"""Exercise the launcher's POSIX helpers without a game or a device."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = ROOT / "package/launch.sh"
shell = os.environ.get("SH", "sh")
subprocess.run([shell, "-n", str(source)], check=True)
subprocess.run([shell, "-n", str(ROOT / "package/run.sh")], check=True)
script = source.read_text(encoding="utf-8")
helpers = script[script.index("safe_to_run(){"):script.index("SCOPE=/tmp/")]
helpers = helpers.replace("/sys/class/power_supply/axp2202-battery/capacity", "battery")
helpers = helpers.replace("/sys/class/power_supply/axp2202-usb/online", "usb")
helpers = helpers.replace("/proc/meminfo", "memory")
assert not any(x in helpers for x in ("/sys/", "/proc/"))
tests = r"""
printf '9\n' > battery
printf '0\n' > usb
printf 'MemTotal: 800000 kB\nMemAvailable: 81920 kB\n' > memory
safe_to_run 81920
if safe_to_run 350001; then exit 10; fi
test "$reason" = 'low RAM 81920 kB'
printf '8\n' > battery
if safe_to_run 81920; then exit 11; fi
test "$reason" = 'low battery 8%'
printf '1\n' > usb
safe_to_run 81920
printf 'MemTotal: 800000 kB\n' > memory
if safe_to_run 81920; then exit 12; fi
test "$reason" = 'memory status unavailable'

SAVES=slots
T=first
restore_slots
printf 'example save\n' >first/game/Save4
printf 'unrelated\n' >first/game/other
store_slots
test ! -f slots/other
cmp -s first/game/Save4 slots/Save4
T=second
restore_slots
cmp -s first/game/Save4 second/game/Save4
: >second/game/Save4
if store_slots; then exit 13; fi
cmp -s first/game/Save4 slots/Save4
printf 'updated save\n' >second/game/Save4
store_slots
cmp -s second/game/Save4 slots/Save4
test ! -f slots/Save4.pending

filter_errors > actual <<'INPUT'
Crash handler installed
HOTKEY watching=/dev/input/example
STOP_GUARD: hotkey watcher stopped
HOTKEY Start+Select SIGTERM guard=123
STOP_GUARD: hotkey watcher stopped
STOP_GUARD: low RAM 80000 kB
fatal renderer failure
INPUT
printf 'STOP_GUARD: hotkey watcher stopped\nSTOP_GUARD: low RAM 80000 kB\nfatal renderer failure\n' > expected
cmp -s actual expected
awk 'BEGIN {for (i=0;i<10000;i++) print "error repeated"}' | filter_errors > bounded
"""
with tempfile.TemporaryDirectory() as temp:
    folder = Path(temp)
    for d in ("slots", "first/game", "second/game"):
        (folder / d).mkdir(parents=True)
    subprocess.run([shell, "-eu"], cwd=folder, input=helpers + tests,
                   encoding="utf-8", check=True)
    assert 0 < (folder / "bounded").stat().st_size <= 65536
print("PASS: safety thresholds, slot round trip, empty save protection and log filter")
