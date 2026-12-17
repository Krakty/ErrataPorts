#!/bin/bash
# HaikuPorts issue #15217: pngquant and libimagequant both provided
# lib:libimagequant and devel:libimagequant and shipped lib/libimagequant.so.0,
# so with both installed one library shadowed the other.
# Run with pngquant and libimagequant installed (pkgman install pngquant
# libimagequant). Checks that pngquant does not provide or ship libimagequant,
# that the system's libimagequant comes from the libimagequant package and
# that pngquant works.
set -u
failures=0
fail() { echo "FAIL: $*"; failures=$((failures + 1)); }

pngquantPackage=$(ls /boot/system/packages/pngquant-[0-9]*.hpkg 2>/dev/null | head -1)
[ -n "$pngquantPackage" ] || { echo "FAIL: pngquant is not installed"; exit 1; }
echo "pngquant package: ${pngquantPackage##*/}"

if package list -i "$pngquantPackage" | grep -E "^[[:space:]]*provides" \
		| grep -q imagequant; then
	fail "pngquant provides libimagequant"
fi
if package list -p "$pngquantPackage" | grep -q imagequant; then
	fail "pngquant ships libimagequant files"
fi
if ls /boot/system/packages/pngquant_devel-*.hpkg > /dev/null 2>&1; then
	fail "pngquant_devel is installed"
fi

owner=$(catattr -d SYS:PACKAGE /boot/system/lib/libimagequant.so.0 2>/dev/null)
echo "lib/libimagequant.so.0 comes from: ${owner:-nothing}"
case "$owner" in
	libimagequant-*) ;;
	*) fail "lib/libimagequant.so.0 does not come from libimagequant";;
esac

dir=$(mktemp -d) || exit 1
trap 'rm -rf "$dir"' EXIT
# a 32 bit RGBA PNG to quantize
cp /boot/system/data/artwork/HAIKU\ logo\ -\ white\ on\ blue\ -\ normal.png \
	"$dir/in.png" 2>/dev/null \
	|| cp "$(find /boot/system/data -name '*.png' | head -1)" "$dir/in.png"
if pngquant --force --output "$dir/out.png" 16 "$dir/in.png" \
		&& [ -s "$dir/out.png" ]; then
	echo "pngquant $(pngquant --version) quantized a PNG"
else
	fail "pngquant failed"
fi

[ $failures = 0 ] && echo PASS || echo FAIL
[ $failures = 0 ]
