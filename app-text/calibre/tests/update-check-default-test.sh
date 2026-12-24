#!/bin/sh
# SPDX-License-Identifier: MIT
#
# Test for haikuports#11265: the packaged calibre must not check for updates
# unless asked to (calibre is updated through pkgman). Parses an empty
# command line with calibre's own GUI option parser.
# Exit 0 = PASS, 1 = FAIL.

out=$(calibre-debug -c "from calibre.gui2.main import option_parser
opts, args = option_parser().parse_args([])
print('no_update_check=%s' % opts.no_update_check)" 2>&1)
echo "$out" | tail -1
case "$out" in
*no_update_check=True*) echo PASS; exit 0 ;;
*) echo "FAIL: calibre checks for updates by default"; exit 1 ;;
esac
