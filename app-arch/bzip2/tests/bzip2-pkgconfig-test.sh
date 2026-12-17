#!/bin/bash
# HaikuPorts issue #15212: bzip2_devel lacks a pkg-config file.
# Run with bzip2_devel and pkgconfig installed. Checks that pkg-config finds
# bzip2 and that a program built with its flags links and works.
set -u
fail() { echo "FAIL: $*"; exit 1; }

version=$(pkg-config --modversion bzip2) || fail "pkg-config does not know bzip2"
echo "pkg-config bzip2: $version"
flags=$(pkg-config --cflags --libs bzip2) || fail "no flags for bzip2"
echo "flags: $flags"

dir=$(mktemp -d) || fail "mktemp"
trap 'rm -rf "$dir"' EXIT
cat > "$dir/t.c" << 'EOF'
#include <bzlib.h>
#include <stdio.h>
#include <string.h>

int
main()
{
	char in[] = "bzip2 pkg-config test bzip2 pkg-config test";
	char packed[256], unpacked[256];
	unsigned int packedLength = sizeof(packed);
	unsigned int unpackedLength = sizeof(unpacked);
	if (BZ2_bzBuffToBuffCompress(packed, &packedLength, in, sizeof(in), 9, 0,
			0) != BZ_OK
		|| BZ2_bzBuffToBuffDecompress(unpacked, &unpackedLength, packed,
			packedLength, 0, 0) != BZ_OK
		|| unpackedLength != sizeof(in) || memcmp(in, unpacked, sizeof(in))) {
		return 1;
	}
	printf("libbz2 %s round trip ok\n", BZ2_bzlibVersion());
	return 0;
}
EOF
# shellcheck disable=SC2086
gcc -o "$dir/t" "$dir/t.c" $flags || fail "could not build with pkg-config flags"
"$dir/t" || fail "round trip failed"
echo PASS
