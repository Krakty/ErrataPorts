#!/bin/bash
# SPDX-License-Identifier: MIT
#
# HaikuPorts #14950: with the installed apache package, the document root
# and the CGI directory must be writable, and a page and a CGI script put
# there must be served. Also checks that no configuration file names the
# package's own /packages/... directory.
#
# Run on Haiku as the user that owns /boot/system, with apache installed
# and port 8080 free. Exits non-zero on failure.
set -u
conf=$(finddir B_SYSTEM_SETTINGS_DIRECTORY)/apache/httpd.conf
failures=0
fail() { echo "FAIL $*"; failures=$((failures + 1)); }

docroot=$(sed -n 's/^DocumentRoot "\(.*\)"/\1/p' "$conf")
cgidir=$(sed -n 's|^ *ScriptAlias /cgi-bin/ "\(.*\)/"|\1|p' "$conf")
echo "DocumentRoot $docroot, cgi-bin $cgidir"

if grep -l "/packages/" "$(dirname "$conf")"/httpd.conf \
		"$(dirname "$conf")"/extra/*.conf; then
	fail "configuration names a /packages/ directory"
fi

page=$docroot/test-14950.html
script=$cgidir/test-14950.cgi
if ! echo "<p>written by the test</p>" > "$page" 2>/dev/null; then
	fail "document root $docroot is not writable"
fi
if ! printf '#!/bin/sh\necho "Content-Type: text/plain"\necho\necho cgi works\n' \
		> "$script" 2>/dev/null || ! chmod +x "$script"; then
	fail "CGI directory $cgidir is not writable"
fi

[ -f "$docroot/index.html" ] || fail "no default index.html in $docroot"

if [ $failures -eq 0 ]; then
	# Listen on 8080 and enable mod_cgid for this run only.
	httpd -C "Listen 8080" -c "LoadModule cgid_module lib/apache/mod_cgid.so" \
		-c "PidFile $(finddir B_SYSTEM_VAR_DIRECTORY)/run/httpd-test-14950.pid" \
		-k start 2>&1
	sleep 2
	out=$(curl -s http://127.0.0.1:8080/test-14950.html)
	[ "$out" = "<p>written by the test</p>" ] && echo "ok   page served" \
		|| fail "page: '$out'"
	out=$(curl -s http://127.0.0.1:8080/cgi-bin/test-14950.cgi)
	[ "$out" = "cgi works" ] && echo "ok   CGI script run" \
		|| fail "CGI: '$out'"
	httpd -C "Listen 8080" \
		-c "PidFile $(finddir B_SYSTEM_VAR_DIRECTORY)/run/httpd-test-14950.pid" \
		-k stop 2>&1
fi
rm -f "$page" "$script"

[ $failures -eq 0 ] && echo "all passed" || { echo "$failures failure(s)"; exit 1; }
