#!/bin/sh
# Firefox's pingsender (sends telemetry pings, e.g. at shutdown) has no
# libcurl NEEDED entry: it dlopen()s "libcurl.so", then "libcurl.so.4" and
# a few other names. Without the curl package nothing provides them and
# pingsender gives up silently (runtime_loader logs "Cannot open file
# libcurl.so"). The firefox package must therefore require lib:libcurl.
#
# Usage: pingsender-test.sh <firefox .hpkg> [Firefox app directory]
# Checks that the package requires lib:libcurl, and that the installed
# pingsender delivers a ping to a local HTTP server ("localhost" is one of
# the destinations pingsender accepts).
set -u
hpkg=$1
appdir=${2:-/boot/system/apps/Firefox}
here=$(cd "$(dirname "$0")" && pwd)
port=8765
work=$(mktemp -d "${TMPDIR:-/tmp}/pingsender-test.XXXXXX")
trap 'rm -rf "$work"' EXIT
fail=0

if package list -i "$hpkg" | grep -q "requires: lib:libcurl"; then
	echo "ok   $(basename "$hpkg") requires lib:libcurl"
else
	echo "FAIL $(basename "$hpkg") does not require lib:libcurl"
	fail=1
fi

python3 "$here/ping_server.py" $port > "$work/server.log" 2>&1 &
server=$!
sleep 2
echo '{"type":"test"}' > "$work/ping.json"
"$appdir/pingsender" "http://localhost:$port/submit/test" "$work/ping.json"
status=$?
sleep 1
kill $server 2>/dev/null
if [ $status -eq 0 ] && grep -q "^POST /submit/test" "$work/server.log" \
		&& [ ! -e "$work/ping.json" ]; then
	echo "ok   pingsender delivered the ping"
else
	echo "FAIL pingsender exit status $status, server log:"
	cat "$work/server.log"
	fail=1
fi
[ $fail -eq 0 ] && echo PASS
exit $fail
