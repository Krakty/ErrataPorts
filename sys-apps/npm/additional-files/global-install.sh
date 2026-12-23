#!/bin/sh
# Reproducer for haikuports#13741: "npm install -g" must not install into
# the read-only /boot/system/lib/node_modules. Works offline: it installs a
# tiny package from a local directory globally, runs its command and removes
# it again. Exits 0 on success.
set -e

prefix=$(npm config get prefix)
echo "global prefix: $prefix"
case "$prefix" in
/boot/system|/boot/system/*)
	echo "FAIL: global prefix is in the read-only system packagefs"
	exit 1
	;;
esac

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/hp13741-hello/bin"
cat > "$work/hp13741-hello/package.json" <<'EOF'
{ "name": "hp13741-hello", "version": "1.0.0",
  "bin": { "hp13741-hello": "bin/hello.js" } }
EOF
printf '#!/usr/bin/env node\nconsole.log("hello from npm -g");\n' \
	> "$work/hp13741-hello/bin/hello.js"
chmod +x "$work/hp13741-hello/bin/hello.js"

npm install -g --install-links "$work/hp13741-hello"
out=$("$prefix/bin/hp13741-hello")
npm uninstall -g hp13741-hello
if [ "$out" != "hello from npm -g" ]; then
	echo "FAIL: installed command printed '$out'"
	exit 1
fi
echo "PASS"
