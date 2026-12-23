#!/bin/sh
# SPDX-License-Identifier: MIT
#
# Test for haikuports#879: mc's writable settings (auto-merge files under
# settings/mc) must not reference the versioned package directory
# /packages/mc-<version>-<revision>/, which disappears when mc is updated or
# downgraded, and every helper script they reference must exist.
# Usage: ext-paths-test.sh [settings dir]   (default: system settings/mc)
# Exit 0 = PASS, 1 = FAIL.

dir=${1:-$(finddir B_SYSTEM_SETTINGS_DIRECTORY)/mc}
fail=0

if grep -rnF "/packages/" "$dir"; then
	echo "FAIL: settings reference versioned /packages/ paths (above)"
	fail=1
fi

# Every absolute path to a helper script must resolve.
for script in $(grep -rhoE '/[^ ]*/mc/ext\.d/[a-z0-9_]+\.sh' "$dir" | sort -u); do
	if [ -e "$script" ]; then
		echo "ok   $script"
	else
		echo "FAIL missing $script"
		fail=1
	fi
done

[ $fail = 0 ] && echo PASS || echo FAIL
exit $fail
