#!/bin/sh
# Reproducer for haikuports#4316. Configures, builds and runs the test
# program twice: linked plainly and linked as PIE. Exits 0 when both link
# and run.
set -e
src=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
for pie in OFF ON; do
	cmake -S "$src" -B "$work/$pie" -DPIE_LINK=$pie >/dev/null
	cmake --build "$work/$pie"
	"$work/$pie/pie_tls"
	echo "PASS (PIE_LINK=$pie)"
done
