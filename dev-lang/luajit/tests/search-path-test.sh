#!/bin/sh
# SPDX-License-Identifier: MIT
#
# Test for haikuports#10662: luajit must search the user's non-packaged tree
# (/boot/home/config/non-packaged) for Lua and C modules, as the lua 5.x ports
# do, besides its own package and /boot/system/non-packaged.
# Exit 0 = PASS, 1 = FAIL.

luajit=${1:-luajit}
home=/boot/home/config/non-packaged
fail=0

check() {
	what=$1 want=$2
	got=$("$luajit" -e "print(package.$what)")
	case ";$got;" in
	*";$want;"*) echo "ok   package.$what has $want" ;;
	*) echo "FAIL package.$what lacks $want"; echo "     $got"; fail=1 ;;
	esac
}

check path "$home/data/lua/5.1/?.lua"
check path "$home/data/lua/5.1/?/init.lua"
check cpath "$home/lib/lua/5.1/?.so"
# The system locations must still be there.
check path "./?.lua"
"$luajit" -e "print(package.path)" | grep -q '/non-packaged/data/lua/5.1/?.lua' \
	|| { echo "FAIL system non-packaged path missing"; fail=1; }

[ $fail = 0 ] && echo PASS || echo FAIL
exit $fail
