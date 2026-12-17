#!/bin/bash
# SPDX-License-Identifier: MIT
#
# HaikuPorts #15157: shiboken6 must find clang's built-in headers
# (stddef.h, stdarg.h) without LLVM_INSTALL_DIR or CLANG_INSTALL_DIR in the
# environment. On Haiku llvm-config --libdir is /boot/system/develop/lib,
# which has no clang/ directory, so the generator failed with
# "'stddef.h' file not found".
#
# usage: test-shiboken-builtin-headers.sh <shiboken6 binary>
set -u
shiboken=${1:?usage: $0 <shiboken6 binary>}
shiboken=$(realpath "$shiboken")
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
cd "$dir"

cat > test.h <<'EOF'
#include <stddef.h>
#include <stdarg.h>

class Sized {
public:
    size_t size() const { return offsetof(Sized, m_size) + m_size; }
private:
    size_t m_size = 0;
};
EOF
cat > typesystem.xml <<'EOF'
<?xml version="1.0"?>
<typesystem package="stddeftest">
    <primitive-type name="size_t"/>
    <value-type name="Sized"/>
</typesystem>
EOF

unset LLVM_INSTALL_DIR CLANG_INSTALL_DIR
echo "llvm-config $(llvm-config --version): --libdir $(llvm-config --libdir)," \
	"--prefix $(llvm-config --prefix)"
"$shiboken" --generator-set=shiboken --output-directory=out \
	test.h typesystem.xml > run.log 2>&1
status=$?
grep -iE "file not found|findClangBuiltInIncludesDir|error" run.log \
	| sort -u | head -10
if [ $status -eq 0 ] && [ -f out/stddeftest/sized_wrapper.cpp ] \
		&& ! grep -qi "file not found" run.log; then
	echo "PASS: generated stddeftest/sized_wrapper.cpp"
else
	echo "FAIL: shiboken6 exit status $status"
	exit 1
fi
