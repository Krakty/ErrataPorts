#!/bin/bash
# HaikuPorts issue #15224: groff's build prerequisites cmd:psselect (psutils,
# Python) and the netpbm commands only feed configure's check for building
# the HTML documentation, which also needs gs and is never built.
# Reproducer:
#  1. haikuporter -S groff with psutils and netpbm installed: keep the hpkg as
#     <with>; uninstall them, then haikuporter -S groff with this recipe:
#     <without> (before this change, it stops at "build-prerequires
#     cmd:pnmcrop ... could not be resolved").
#  2. groff-package-test.sh <with>.hpkg <without>.hpkg
# Passes when both packages have the same files and the installed groff
# renders a man page.
set -u
[ $# = 2 ] || { echo "usage: $0 <with.hpkg> <without.hpkg>"; exit 2; }
strip() { package list -p "$1" | sed 's/groff-[0-9.]*-[0-9]*/groff-V/' | sort; }
if ! diff <(strip "$1") <(strip "$2"); then
	echo "FAIL: the packages differ"
	exit 1
fi
echo "same $(strip "$1" | wc -l) entries"
out=$(printf '.TH T 1\n.SH NAME\ngroff test \\- works\n' | groff -man -Tutf8 2>&1)
echo "$out" | grep -q "groff test - works" || { echo "FAIL: groff: $out"; exit 1; }
echo PASS
