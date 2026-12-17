#!/bin/sh
# Reproducer for HaikuPorts #9365: dig aborted with
# "socket.c:3154: REQUIRE(readable || writeable) failed" on every TCP query
# (dig +tcp, and dig ... any after truncation). Needs no network: a local
# TCP listener accepts the connection and closes it after a second, so the
# TCP socket sits idle in select() while dig's other descriptors wake the
# watcher. Before the fix dig aborts (exit status > 9, "REQUIRE" on stderr);
# after it, dig reports the closed connection and exits with status 9 or 10.
#
# Usage: dig-tcp-select-test.sh [path-to-dig]   (needs python3)
dig=${1:-dig}
port=5399
fail=0
for i in 1 2 3; do
	out=$(python3 - "$dig" "$port" <<'EOF'
import socket, subprocess, sys, threading, time
dig, port = sys.argv[1], int(sys.argv[2])
s = socket.socket()
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("127.0.0.1", port))
s.listen(5)
def serve():
    while True:
        c, _ = s.accept()
        time.sleep(1)
        c.close()
threading.Thread(target=serve, daemon=True).start()
r = subprocess.run([dig, "+tcp", "+tries=1", "+time=3", "-p", str(port),
    "@127.0.0.1", "example.org"], capture_output=True, text=True)
print(r.returncode)
print(r.stderr)
EOF
)
	rc=$(echo "$out" | head -n 1)
	if echo "$out" | grep -q "REQUIRE" || [ "$rc" -lt 0 ] 2>/dev/null \
			|| [ "$rc" -gt 10 ] 2>/dev/null; then
		echo "run $i: FAIL (exit $rc)"
		echo "$out" | sed -n 2,3p
		fail=$((fail + 1))
	else
		echo "run $i: ok (exit $rc)"
	fi
done
if [ $fail -ne 0 ]; then
	echo "FAIL: $fail of 3 runs aborted"
	exit 1
fi
echo "PASS"
