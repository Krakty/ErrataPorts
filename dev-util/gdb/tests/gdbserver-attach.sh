#!/bin/sh
# SPDX-License-Identifier: MIT
# haikuports#14041: "gdbserver --attach" to a running multi-threaded
# program. Continuing must not stop with a SIGTRAP left over from the
# attach (each thread's initial stop used to stay queued in gdbserver),
# and the program must run to its end.
# Usage: gdbserver-attach.sh [gdb] [gdbserver]
set -u
gdb=${1:-gdb}
gdbserver=${2:-gdbserver}
port=${PORT:-1241}
prog= server=
work=$(mktemp -d /tmp/gdbserver-attach.XXXXXX)
trap 'kill $prog $server 2>/dev/null; rm -rf "$work"' EXIT

cat > "$work/mt.c" <<'EOF'
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

static void *
worker(void *arg)
{
	(void)arg;
	sleep(6);
	return NULL;
}

int
main(void)
{
	pthread_t t[2];
	for (int i = 0; i < 2; i++)
		pthread_create(&t[i], NULL, worker, NULL);
	for (int i = 0; i < 2; i++)
		pthread_join(t[i], NULL);
	puts("mt done");
	return 0;
}
EOF
cc -g -o "$work/mt" "$work/mt.c" -lpthread || exit 1

"$work/mt" > "$work/mt.log" 2>&1 &
prog=$!
sleep 1
"$gdbserver" --attach ":$port" $prog > "$work/server.log" 2>&1 &
server=$!
sleep 2
"$gdb" -nx -batch -ex "target remote :$port" -ex "info threads" \
	-ex "continue" "$work/mt" > "$work/gdb.log" 2>&1
wait $server 2>/dev/null
cat "$work/gdb.log"

fail=0
if grep -q "SIGTRAP" "$work/gdb.log"; then
	echo "FAIL continuing after the attach stopped with SIGTRAP"
	fail=1
elif grep -q "exited normally" "$work/gdb.log"; then
	echo "ok   the program ran to its end"
else
	echo "FAIL the program did not run to its end"
	fail=1
fi
[ $fail -eq 0 ] && echo PASS
exit $fail
