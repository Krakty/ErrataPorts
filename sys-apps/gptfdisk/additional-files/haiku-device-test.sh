#!/bin/sh
# Reproducer for haikuports/haikuports#13110: gdisk could not read any
# /dev/disk/.../raw device on Haiku. Run it as root on an installed
# gptfdisk; it only reads (gdisk -l, sgdisk -p) and needs no spare disk.
#
# Before the fix: "Error -2147454938 when determining sector size!" on every
# call and "Disk is too small to hold GPT data (0 sectors)!" for the device.
# After: the device reports its real size and no errors, and a disk image
# file gets no spurious sector size errors either.
#
# Usage: haiku-device-test.sh [raw device]   (default: first readable raw disk)

dev=$1
if [ -z "$dev" ]; then
	# the first raw disk that has a medium (an empty CD drive can't be read)
	for d in $(find /dev/disk -name raw 2>/dev/null); do
		if dd if="$d" of=/dev/null bs=512 count=1 2>/dev/null; then
			dev=$d
			break
		fi
	done
fi
[ -n "$dev" ] || { echo "no raw disk device found"; exit 2; }

fail=0
out=$(echo q | gdisk -l "$dev" 2>&1)
echo "$out" | grep -q "when determining sector size" \
	&& { echo "FAIL: sector size error for $dev"; fail=1; }
echo "$out" | grep -q "no known platform" \
	&& { echo "FAIL: no known platform for $dev"; fail=1; }
echo "$out" | grep -q "too small to hold GPT" \
	&& { echo "FAIL: $dev reported as 0 sectors"; fail=1; }
sectors=$(echo "$out" | sed -n "s|^Disk $dev: \([0-9]*\) sectors.*|\1|p")
if [ -z "$sectors" ] || [ "$sectors" -eq 0 ]; then
	echo "FAIL: no disk size for $dev"; fail=1
else
	echo "ok: $dev has $sectors sectors"
fi

img=$(mktemp)
dd if=/dev/zero of="$img" bs=1048576 count=8 2>/dev/null
out=$(sgdisk -n 1:2048:+2M "$img" 2>&1; sgdisk -p "$img" 2>&1)
rm -f "$img"
echo "$out" | grep -q -e "when determining sector size" -e "no known platform" \
	-e "Platform not recognized" \
	&& { echo "FAIL: spurious errors for a disk image file"; fail=1; }
echo "$out" | grep -q "^Disk $img: 16384 sectors" \
	|| { echo "FAIL: wrong size for disk image file"; fail=1; }
[ $fail -eq 0 ] && echo PASS
exit $fail
