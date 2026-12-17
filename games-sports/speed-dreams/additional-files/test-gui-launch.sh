#!/bin/bash
# Reproducer for haikuports#10359: Speed Dreams started from Deskbar or
# Tracker (no TERM in the environment) never reached its menu. SDL changed
# the current dir to the executable's dir, so every data/... path failed and
# the game aborted with "No race manager available".
#
# Run in a desktop session with speed_dreams installed. PASS when the game
# is still running after $wait seconds and logged no data file errors.
set -u
exe=${1:-/boot/system/apps/SpeedDreams/games/speed-dreams-2}
wait=${2:-20}
log=$(mktemp)
env -u TERM "$exe" > "$log" 2>&1 &
pid=$!
sleep "$wait"
alive=no
kill -0 $pid 2>/dev/null && alive=yes
kill $pid 2>/dev/null
wait $pid 2>/dev/null
bad=$(grep -E "No race manager|Can't open file" "$log" | head -5)
echo "running after ${wait}s: $alive"
[ -n "$bad" ] && echo "errors:" && echo "$bad"
rm -f "$log"
if [ $alive = yes ] && [ -z "$bad" ]; then
	echo PASS
	exit 0
fi
echo FAIL
exit 1
