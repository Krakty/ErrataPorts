#!/bin/bash
# SPDX-License-Identifier: MIT
#
# Checks an llvmNN_python310 package (HaikuPorts issue #13976): the package
# only ships lit, whose entry script and module need nothing from setuptools,
# so the package must not require setuptools_python310 at runtime, and lit
# must run with setuptools and pkg_resources unavailable.
#
# Usage: test-lit-without-setuptools.sh <llvmNN_python310-*.hpkg>
# Run on Haiku. Exits non-zero on failure.
set -u
hpkg=$(realpath "$1")
work=$(mktemp -d "$PWD/lit-test.XXXXXX")
trap 'rm -rf "$work"' EXIT
failures=0

# 1. Runtime requirements.
if package list -i "$hpkg" | grep -A20 '^\s*requires:' | grep -q setuptools; then
	echo "FAIL: $hpkg requires setuptools:"
	package list -i "$hpkg" | grep setuptools
	failures=$((failures + 1))
else
	echo "ok   no setuptools in the requirements"
fi

# 2. lit from the package runs without setuptools/pkg_resources.
(cd "$work" && package extract "$hpkg") || exit 2
script=$work/bin/lit
python=$(head -1 "$script" | sed 's/^#!//')
python=$(basename "$python")
site=$(ls -d "$work"/lib/python3*/vendor-packages)
out=$(cd "$work" && PYTHONPATH="$site" "$python" -c '
import sys
sys.modules["setuptools"] = None
sys.modules["pkg_resources"] = None
sys.argv = ["lit", "--version"]
exec(compile(open("'"$script"'").read(), "lit", "exec"))
' 2>&1)
status=$?
if [ $status -ne 0 ] || ! grep -q "^lit " <<<"$out"; then
	echo "FAIL: lit without setuptools: status $status: $out"
	failures=$((failures + 1))
else
	echo "ok   lit without setuptools: $out"
fi

[ $failures -eq 0 ] && echo "all passed" || { echo "$failures failure(s)"; exit 1; }
