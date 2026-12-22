#!/bin/bash
# SPDX-License-Identifier: MIT
#
# HaikuPorts issue #13043: launching Drawterm shows an empty window with the
# desktop visible through it.
# Usage: drawterm-window-test.sh [path to drawterm]  (default: the installed
# /boot/system/apps/Drawterm). Needs a running desktop.
# Starts Drawterm, waits for its window, takes a screenshot and checks with
# window_contents that the window's contents are drawn (before the fix the
# view's bitmap was B_RGBA32 and drawterm's XRGB32 pixels have alpha 0, so
# app_server drew nothing and the desktop showed through).
set -u
here=$(cd "$(dirname "$0")" && pwd)
app=${1:-/boot/system/apps/Drawterm}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

g++ -o "$work/window_contents" "$here/window_contents.cpp" -lbe \
	-ltranslation || exit 2

"$app" > "$work/drawterm.log" 2>&1 &
pid=$!
frame=
for i in $(seq 30); do
	sleep 1
	frame=$(hey "$pid" get Frame of Window 0 2>/dev/null \
		| sed -n 's/.*BRect(\(.*\)).*/\1/p')
	[ -n "$frame" ] && break
done
if [ -z "$frame" ]; then
	echo "FAIL: no Drawterm window"
	kill "$pid" 2>/dev/null
	exit 1
fi
sleep 3
screenshot -s "$work/shot.png" > /dev/null 2>&1
hey "$pid" quit > /dev/null 2>&1
sleep 1
kill "$pid" 2>/dev/null

# Frame is the content area in screen coordinates; stay clear of the border.
read -r l t r b <<< "$(echo "$frame" | tr -d ' ' | tr ',' ' ' \
	| awk '{ printf "%d %d %d %d", $1 + 4, $2 + 4, $3 - 4, $4 - 4 }')"
echo "window contents: $l,$t - $r,$b"
"$work/window_contents" "$work/shot.png" "$l" "$t" "$r" "$b"
