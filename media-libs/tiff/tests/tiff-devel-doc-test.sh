#!/bin/bash
# HaikuPorts issue #15172: tiff_devel carried the whole libtiff HTML
# documentation (393 of its entries).
# Usage: tiff-devel-doc-test.sh <tiff_devel.hpkg> [<tiff_doc.hpkg>]
# Passes when the devel package has no develop/documentation entries, the
# doc package (if given) has them, and the installed devel package still
# builds and links a program against libtiff through pkg-config.
set -u
[ $# -ge 1 ] || { echo "usage: $0 <tiff_devel.hpkg> [<tiff_doc.hpkg>]"; exit 2; }
fail=0
docs=$(package list -p "$1" | grep -c '^develop/documentation/')
echo "$(basename "$1"): $docs develop/documentation entries"
[ "$docs" = 0 ] || fail=1
if [ $# -ge 2 ]; then
	docs=$(package list -p "$2" | grep -c '^develop/documentation/tiff/')
	echo "$(basename "$2"): $docs develop/documentation/tiff entries"
	[ "$docs" -gt 0 ] || fail=1
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cat > "$work/t.c" <<'EOF'
#include <stdio.h>
#include <tiffio.h>
int main(void)
{
	TIFF* tif = TIFFOpen("t.tif", "w");
	if (tif == NULL)
		return 1;
	unsigned char row[4] = { 1, 2, 3, 4 };
	TIFFSetField(tif, TIFFTAG_IMAGEWIDTH, 4);
	TIFFSetField(tif, TIFFTAG_IMAGELENGTH, 1);
	TIFFSetField(tif, TIFFTAG_BITSPERSAMPLE, 8);
	TIFFSetField(tif, TIFFTAG_SAMPLESPERPIXEL, 1);
	TIFFSetField(tif, TIFFTAG_PHOTOMETRIC, PHOTOMETRIC_MINISBLACK);
	TIFFWriteScanline(tif, row, 0, 0);
	TIFFClose(tif);
	printf("%s\n", TIFFGetVersion());
	return 0;
}
EOF
if (cd "$work" && gcc -o t t.c $(pkg-config --cflags --libs libtiff-4) \
		&& ./t | head -1); then
	echo "builds and runs against libtiff"
else
	echo "cannot build against libtiff"
	fail=1
fi
[ $fail = 0 ] && echo PASS || echo FAIL
exit $fail
