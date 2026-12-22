#!/bin/sh
# SPDX-License-Identifier: MIT
#
# Configure, build and run the find_package(Protobuf CONFIG) test project
# against the installed protobuf_devel. Needs cmake, make and g++.
# Exit 0 = PASS, 1 = FAIL.

src=$(cd "$(dirname "$0")" && pwd)
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT

cmake -S "$src" -B "$build" > "$build/configure.log" 2>&1 \
	|| { tail -20 "$build/configure.log"; echo "FAIL: configure"; exit 1; }
grep 'Protobuf_VERSION' "$build/configure.log"
make -C "$build" > "$build/build.log" 2>&1 \
	|| { tail -20 "$build/build.log"; echo "FAIL: build"; exit 1; }
"$build/hello" || exit 1
