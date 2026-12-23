#!/bin/sh
# SPDX-License-Identifier: MIT
# HaikuPorts #13601 (Qt system tray icons in the Deskbar), with QMPlay2.
# Run in the guest desktop session:
#   tray-test.sh hidden   TrayVisible=false: QMPlay2 must add no Deskbar replicant
#   tray-test.sh stall    TrayVisible=true: one replicant; stop the Deskbar for
#                         10 s so the heartbeats are missed, then exactly one remains
# Prints the Deskbar shelf replicant count at each step; PASS/FAIL at the end.
# Before the fix: "hidden" shows one replicant too many (the tray icon was
# installed before init()), "stall" shows two (the old replicant was not
# removed before the new one was installed).
set -u
mode=$1
app=/boot/system/apps/QMPlay2/QMPlay2
ini=/boot/home/config/settings/QMPlay2/QMPlay2.ini
count() {
	timeout 10 hey Deskbar count Replicant of Shelf of View Status of Window Deskbar \
		| sed -n 's/.*"result" (B_INT32_TYPE) : \([0-9]*\).*/\1/p'
}
stopapp() {
	# QMPlay2 does not answer a scripted B_QUIT_REQUESTED: never wait for it
	timeout 5 hey QMPlay2 quit > /dev/null 2>&1
	sleep 3
	for p in $(ps | awk '$1 == "'$app'" {print $(NF-3)}'); do kill $p; done
	sleep 3
	for p in $(ps | awk '$1 == "'$app'" {print $(NF-3)}'); do kill -9 $p; done
}
stopapp
# start from a clean shelf: restart the Deskbar (drops orphaned replicants)
timeout 10 hey Deskbar quit > /dev/null 2>&1; sleep 3
(nohup /boot/system/Deskbar > /dev/null 2>&1 < /dev/null &)
sleep 5
base=$(count)
echo "replicants before start: $base"
mkdir -p $(dirname $ini)
if [ "$mode" = hidden ]; then tray=false; else tray=true; fi
if grep -q '^TrayVisible=' $ini 2>/dev/null; then
	sed -i "s/^TrayVisible=.*/TrayVisible=$tray/" $ini
elif grep -q '^\[General\]' $ini 2>/dev/null; then
	sed -i "s/^\[General\]/[General]\nTrayVisible=$tray/" $ini
else
	printf '[General]\nTrayVisible=%s\n' $tray >> $ini
fi
grep TrayVisible $ini
(nohup $app > /boot/home/qmp.log 2>&1 < /dev/null &)
sleep 20
n=$(count)
echo "replicants with QMPlay2 running: $n"
expect=$base
[ "$mode" = stall ] && expect=$((base + 1))
if [ "$mode" = stall ]; then
	db=$(ps | awk '$1 ~ /Deskbar$/ {print $(NF-3); exit}')
	echo "stopping Deskbar team $db for 10 s"
	kill -STOP $db; sleep 10; kill -CONT $db
	sleep 15
	n=$(count)
	echo "replicants after the missed heartbeats: $n"
fi
screenshot -s /boot/home/tray-$mode.png > /dev/null 2>&1
stopapp
echo "replicants after quit: $(count)"
if [ "$n" = "$expect" ]; then echo "PASS ($mode): $n replicants, expected $expect"
else echo "FAIL ($mode): $n replicants, expected $expect"; exit 1; fi
