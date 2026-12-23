#!/bin/sh
# SPDX-License-Identifier: MIT
#
# Encodes a generated 8-frame 64x64 YUV 4:2:0 clip with uvg266 and checks
# that a VVC bitstream comes out.
#
# Usage: uvg266-smoke-test.sh [path to uvg266]   (needs python3)

uvg266=${1:-uvg266}
work=$(mktemp -d) || exit 2
trap 'rm -rf "$work"' EXIT

python3 -c "
import sys
w, h, frames = 64, 64, 8
out = open(sys.argv[1], 'wb')
for f in range(frames):
	out.write(bytes(((x + y + 4 * f) & 255) for y in range(h) for x in range(w)))
	out.write(bytes([128 + f]) * (w * h // 2))
" "$work/in.yuv" || exit 2

if ! "$uvg266" -i "$work/in.yuv" --input-res 64x64 -o "$work/out.vvc" \
		> "$work/log" 2>&1; then
	cat "$work/log"
	echo "FAIL: uvg266 exited with an error"
	exit 1
fi
size=$(wc -c < "$work/out.vvc")
# Annex B start code + VVC NAL header
if [ "$size" -gt 0 ] && od -An -tx1 -N4 "$work/out.vvc" | grep -q "00 00 00 01"; then
	echo "PASS: $size byte VVC bitstream"
	exit 0
fi
echo "FAIL: no VVC bitstream (size $size)"
exit 1
