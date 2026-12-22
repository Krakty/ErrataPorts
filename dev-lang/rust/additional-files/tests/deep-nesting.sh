#!/bin/sh
# SPDX-License-Identifier: MIT
# HaikuPorts #12921 reproducer: rustc parses deeply nested code (as in
# cranelift-codegen's generated ISLE code) with unchecked recursion that
# needs more than the 1 MiB stacker segment an unpatched rustc on Haiku runs
# it on, but far less than rustc's 8 MiB compiler thread stack.
# Usage: deep-nesting.sh <rustc> <workdir> [depth]
# Exit 0: compiled. Exit 1: rustc failed (crashed).
rustc=${1:-rustc}
work=${2:-.}
depth=${3:-300}
src=$work/deep_nesting.rs
{
	echo 'fn main() {'
	printf '    let x: u64 = '
	i=0; while [ $i -lt $depth ]; do printf '(1 + '; i=$((i + 1)); done
	printf '0'
	i=0; while [ $i -lt $depth ]; do printf ')'; i=$((i + 1)); done
	echo ';'
	echo '    println!("{}", x);'
	echo '}'
} > "$src"
"$rustc" --edition 2021 -o "$work/deep_nesting" "$src"
rc=$?
if [ $rc -eq 0 ]; then
	echo "deep-nesting depth $depth: compiled"
	exit 0
fi
echo "deep-nesting depth $depth: rustc FAILED (rc $rc)"
exit 1
