#!/bin/sh
# SPDX-License-Identifier: MIT
#
# bash must support /dev/tcp/<host>/<port> redirections. Before bash was
# linked with libnetwork, configure found no getaddrinfo(), bash was built
# without networking ("not supported without networking"), and with GCC 15
# lib/sh/netopen.c failed to compile at all.
#
# Usage: dev-tcp-test.sh [path to bash]   (needs python3 for the listener)

bash=${1:-/bin/bash}
port=$((20000 + $$ % 10000))
out=$(mktemp) || exit 2
trap 'rm -f "$out"' EXIT

python3 -c "
import socket, sys
s = socket.socket()
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(('127.0.0.1', $port))
s.listen(1)
s.settimeout(10)
c, _ = s.accept()
c.sendall(b'hello-from-listener\n')
c.close()
" &
listener=$!
sleep 1

"$bash" -c "exec 3<>/dev/tcp/127.0.0.1/$port && read -r line <&3 && echo \"\$line\"" \
	> "$out" 2>&1
kill $listener 2> /dev/null
wait $listener 2> /dev/null

cat "$out"
if grep -qx 'hello-from-listener' "$out"; then
	echo "PASS"
	exit 0
fi
echo "FAIL: $bash could not read from /dev/tcp/127.0.0.1/$port"
exit 1
