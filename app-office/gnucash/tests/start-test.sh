#!/bin/sh
# SPDX-License-Identifier: MIT
# GnuCash must start with a clean environment (no XDG_DATA_DIRS set): with
# the environment file of gnucash-5.14-2 it crashed in
# g_settings_schema_unref(NULL), because XDG_DATA_DIRS={GNC_HOME}/share hid
# /boot/system/data from GLib. Run in a desktop session.
set -u
grep -q '^XDG_DATA_DIRS=.*;/boot/system/data$' \
	/boot/system/settings/gnucash/environment \
	|| echo "environment file: XDG_DATA_DIRS lacks the Haiku data directories"
desktop=$(finddir B_DESKTOP_DIRECTORY)
before=$(ls "$desktop"/GnuCash-*.report 2>/dev/null | wc -l)
env -u XDG_DATA_DIRS /boot/system/apps/GnuCash > /dev/null 2>&1 &
sleep 40
after=$(ls "$desktop"/GnuCash-*.report 2>/dev/null | wc -l)
if [ "$after" -gt "$before" ]; then
	echo "FAIL: GnuCash crashed at start"
	exit 1
fi
if ! kill -0 $! 2>/dev/null; then
	echo "FAIL: GnuCash exited at start"
	exit 1
fi
kill $!
echo "PASS: GnuCash started"
