#!/bin/bash
# HaikuPorts issue #15183: check that every screen saver of screensavers_ai
# puts frames on screen. Run in a desktop session with screensavers_ai
# installed, or give the directory holding the add-ons as $1.
dir=${1:-"/boot/system/add-ons/Screen Savers"}
here=$(cd "$(dirname "$0")" && pwd)
bin=$(mktemp -d)/ssaver_run
g++ -o "$bin" "$here/ssaver_run.cpp" -lbe -lscreensaver -ltranslation || exit 1
failures=0
for saver in 3D-Gears 3D-Pipes CosmicDesktop DarkCity LavaLamp Snowfall \
		Starfield ZX-LOAD; do
	printf '%-14s ' "$saver"
	if timeout 30 "$bin" "$dir/$saver" 3 > "$bin.log" 2>&1; then
		tail -1 "$bin.log"
	else
		failures=$((failures + 1))
		tr '\n' ' ' < "$bin.log"; echo
	fi
done
rm -rf "$(dirname "$bin")"
[ $failures = 0 ] && echo PASS || echo "FAIL: $failures screen savers"
[ $failures = 0 ]
