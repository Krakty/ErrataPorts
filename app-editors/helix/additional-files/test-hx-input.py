#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""HaikuPorts #15109: hx must keep reading terminal input.

Starts hx on a pseudo terminal, types text in several separate bursts,
saves and quits with ":wq". Before the fix hx saw only the first burst
and never quit; after it the file holds the typed text and hx exits.

Usage: test-hx-input.py [path to hx]. Exits non-zero on failure.
"""
import os
import pty
import select
import sys
import tempfile
import time

hx = sys.argv[1] if len(sys.argv) > 1 else "hx"
work = tempfile.mkdtemp(prefix="hx-input-", dir=os.getcwd())
target = os.path.join(work, "typed.txt")

pid, fd = pty.fork()
if pid == 0:
    os.environ["TERM"] = "xterm-256color"
    os.execvp(hx, [hx, target])


def pump(seconds):
    """Read terminal output; answer the device attribute queries."""
    end = time.time() + seconds
    while time.time() < end:
        ready, _, _ = select.select([fd], [], [], 0.1)
        if not ready:
            continue
        try:
            data = os.read(fd, 65536)
        except OSError:
            return
        if b"\x1b[c" in data:
            os.write(fd, b"\x1b[?62;22c")


pump(3)
for burst in [b"i", b"hello", b" ", b"world", b"\x1b", b":wq\r"]:
    os.write(fd, burst)
    pump(1)

status = None
for _ in range(50):
    done, status = os.waitpid(pid, os.WNOHANG)
    if done:
        break
    pump(0.2)
else:
    os.kill(pid, 9)
    os.waitpid(pid, 0)
    print("FAIL: hx did not quit after :wq (input not read)")
    sys.exit(1)

content = open(target).read() if os.path.exists(target) else None
if content is None or content.strip() != "hello world":
    print("FAIL: hx quit with status %s, file content %r" % (status, content))
    sys.exit(1)
print("ok: hx read all input, wrote %r and quit with status %d"
    % (content.strip(), status))
