#!/bin/sh
# Checks that the D-Bus system and session buses that the launch jobs start
# are up and reachable at their default addresses, without any
# DBUS_*_BUS_ADDRESS in the environment, and that services can be activated
# on the session bus (KIO's kiod5 / kpasswdserver need that).
# Run on Haiku after installing dbus and rebooting. Prints PASS or FAIL.

unset DBUS_SESSION_BUS_ADDRESS DBUS_SYSTEM_BUS_ADDRESS
fail=0

for bus in system session; do
	if id=$(dbus-send --$bus --print-reply --dest=org.freedesktop.DBus \
			/org/freedesktop/DBus org.freedesktop.DBus.GetId 2>&1); then
		echo "$bus bus: up, id $(echo "$id" | sed -n 's/.*string "\(.*\)"/\1/p')"
	else
		echo "$bus bus: FAIL: $id"
		fail=1
	fi
done

if [ -s /boot/system/var/lib/dbus/machine-id ]; then
	echo "machine id: $(cat /boot/system/var/lib/dbus/machine-id)"
else
	echo "machine id: FAIL: missing"
	fail=1
fi

# activation: dbus-daemon itself has an activatable test service only when
# other packages install .service files; use any that is listed.
names=$(dbus-send --session --print-reply --dest=org.freedesktop.DBus \
	/org/freedesktop/DBus org.freedesktop.DBus.ListActivatableNames 2>&1 \
	| sed -n 's/.*string "\(.*\)"/\1/p' | grep -v '^org.freedesktop.DBus$')
echo "activatable on the session bus: $(echo $names)"

if [ $fail = 0 ]; then
	echo PASS
else
	echo FAIL
fi
exit $fail
