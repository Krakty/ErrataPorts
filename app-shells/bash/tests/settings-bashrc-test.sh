#!/bin/sh
# SPDX-License-Identifier: MIT
#
# HaikuPorts issue 10673: the bash package shipped settings/bashrc
# (/boot/system/settings/bashrc), but bash is built with only
# ~/config/settings/bashrc as its rc file and never reads a system-wide
# bashrc, so the shipped file is dead. bash-completion is loaded from
# /etc/profile.d/bash_completion.sh (bash_completion package) instead.
#
# Usage: settings-bashrc-test.sh <bash-*.hpkg>
# Fails if the package ships a settings/bashrc that its bash never opens.

pkg=${1:?usage: $0 <bash hpkg>}
work=$(mktemp -d) || exit 2
trap 'rm -rf "$work"' EXIT

package list -p "$pkg" > "$work/list" || { echo "FAIL: cannot list $pkg"; exit 2; }

if ! grep -qx 'settings/bashrc' "$work/list"; then
	echo "PASS: $pkg does not ship settings/bashrc"
	exit 0
fi

(cd "$work" && package extract "$pkg" bin/bash) || { echo "FAIL: cannot extract bin/bash"; exit 2; }
if strings "$work/bin/bash" | grep -qE '^(/boot)?/system/settings/bashrc$'; then
	echo "PASS: settings/bashrc is shipped and bash reads it"
	exit 0
fi
echo "FAIL: $pkg ships settings/bashrc but bash only reads:" \
	"$(strings "$work/bin/bash" | grep 'bashrc$' | tr '\n' ' ')"
exit 1
