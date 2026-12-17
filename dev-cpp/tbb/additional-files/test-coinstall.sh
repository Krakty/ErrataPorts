#!/bin/bash
# Reproducer for haikuports#13209 (follow-up): tbb2018.5 and tbb (oneTBB) could
# not be installed together, both shipped lib/libtbbmalloc*.so.2.
#
# Usage: test-coinstall.sh <dir with tbb and tbb2018.5 hpkgs>
# Installs tbb, tbb2018.5 and tbb2018.5_devel, then builds and runs a program
# against TBB 2018.5 (libtbb.so.2) that uses its scalable allocator, which
# now comes from oneTBB's libtbbmalloc.so.2. PASS if all steps succeed.
set -u
dir=${1:-/boot/home/haikuports/packages}
fail() { echo "FAIL: $*"; exit 1; }

shopt -s nullglob
tbb=( "$dir"/tbb-2022*.hpkg )
old=( "$dir"/tbb2018.5-2018.5-*.hpkg )
oldDevel=( "$dir"/tbb2018.5_devel-2018.5-*.hpkg )
[ ${#tbb[@]} -gt 0 ] && [ ${#old[@]} -gt 0 ] && [ ${#oldDevel[@]} -gt 0 ] \
	|| fail "packages not found in $dir"

pkgman install -y "${tbb[-1]}" "${old[-1]}" > /tmp/tbb-install.log 2>&1 \
	|| { cat /tmp/tbb-install.log; fail "tbb and tbb2018.5 not co-installable"; }
pkgman install -y "${oldDevel[-1]}" > /tmp/tbb-install.log 2>&1 \
	|| { cat /tmp/tbb-install.log; fail "tbb2018.5_devel not installable"; }

for f in libtbb.so.2 libtbb.so.12 libtbbmalloc.so.2 libtbbmalloc_proxy.so.2; do
	[ -e /boot/system/lib/$f ] || fail "/boot/system/lib/$f missing"
done

work=$(mktemp -d)
cat > "$work/t.cpp" << 'EOF'
#include <tbb/parallel_reduce.h>
#include <tbb/blocked_range.h>
#include <tbb/scalable_allocator.h>
#include <tbb/tbb_stddef.h>
#include <cstdio>
int main()
{
	long sum = tbb::parallel_reduce(tbb::blocked_range<long>(0, 100000), 0L,
		[](const tbb::blocked_range<long>& r, long s) {
			for (long i = r.begin(); i != r.end(); i++) {
				long* p = (long*)scalable_malloc(sizeof(long));
				*p = i;
				s += *p;
				scalable_free(p);
			}
			return s;
		}, [](long a, long b) { return a + b; });
	printf("TBB interface %d, sum %ld\n", TBB_INTERFACE_VERSION, sum);
	return sum == 4999950000L ? 0 : 1;
}
EOF
g++ -o "$work/t" "$work/t.cpp" -ltbb -ltbbmalloc || fail "build against tbb2018.5_devel"
ldd=$(objdump -p "$work/t" | grep NEEDED)
echo "$ldd"
echo "$ldd" | grep -q "libtbb.so.2" || fail "not linked to libtbb.so.2"
"$work/t" || fail "program failed"
rm -rf "$work"
echo PASS
