#!/bin/bash
# SPDX-License-Identifier: MIT
#
# HaikuPorts #154: an Allegro 4 program must exit when main() returns.
# Opens a window, draws, returns from main(); Allegro's atexit handler shuts
# the system driver down. The program used to hang in ~BApplication() for
# ever. Needs a running desktop (app_server) and allegro_devel.
#
# Usage: test-allegro-exit.sh. Exits non-zero on failure.
set -u
work=$(mktemp -d "$PWD/allegro-exit.XXXXXX")
trap 'rm -rf "$work"' EXIT
cd "$work" || exit 2

cat > exit.c <<'EOF'
#include <allegro.h>
#include <stdio.h>

int
main(void)
{
	if (allegro_init() != 0)
		return 2;
	install_keyboard();
	install_timer();
	install_mouse();
	set_color_depth(32);
	if (set_gfx_mode(GFX_AUTODETECT_WINDOWED, 320, 200, 0, 0) != 0) {
		printf("set_gfx_mode: %s\n", allegro_error);
		return 2;
	}
	clear_to_color(screen, makecol(0, 128, 0));
	textout_ex(screen, font, "allegro exit test", 10, 10,
		makecol(255, 255, 255), -1);
	rest(500);
	printf("leaving main\n");
	fflush(stdout);
	return 0;
}
END_OF_MAIN()
EOF
gcc -o exit exit.c $(allegro-config --libs) || exit 2

failures=0
for run in 1 2 3; do
	./exit > out.txt 2>&1 &
	pid=$!
	for i in $(seq 100); do
		kill -0 $pid 2>/dev/null || break
		sleep 0.1
	done
	if kill -0 $pid 2>/dev/null; then
		kill -9 $pid
		echo "FAIL run $run: still running 10 s after leaving main: $(cat out.txt)"
		failures=$((failures + 1))
	else
		wait $pid
		echo "ok   run $run: exited with status $?: $(head -1 out.txt)"
	fi
done
[ $failures -eq 0 ] && echo "all passed" || { echo "$failures failure(s)"; exit 1; }
