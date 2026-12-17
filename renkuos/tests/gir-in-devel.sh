#!/bin/sh
# Packaging check for haikuports#13699: GObject introspection data
# (data/gir-1.0/*.gir) and Vala bindings (data/vala) are build-time files and
# belong in the _devel package, so that "devel:" build dependencies pull them
# in. Typelibs (lib/girepository-1.0) stay in the base package.
#
# Usage (on Haiku): gir-in-devel.sh <package.hpkg>...
# Exits 1 if a package that is not a _devel package contains such files.
status=0
for hpkg in "$@"; do
	name=$(basename "$hpkg")
	case "$name" in
	*_devel-*)
		continue
		;;
	esac
	files=$(package list -p "$hpkg" | grep -E '^data/(gir-1\.0/.+\.gir|vala/.+)$')
	if [ -n "$files" ]; then
		echo "FAIL: $name contains devel files:"
		echo "$files" | sed 's/^/	/'
		status=1
	else
		echo "PASS: $name"
	fi
done
exit $status
