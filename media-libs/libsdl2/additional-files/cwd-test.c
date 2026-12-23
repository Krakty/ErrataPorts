/*
 * SDL must keep the process's current working directory.
 *
 * Started without TERM in the environment (from Tracker, Deskbar or
 * launch_roster), SDL2's Haiku backend changed the working directory to the
 * executable's directory when video was initialized. Programs that open data
 * relative to a directory they made current themselves (Speed Dreams,
 * haikuports#10359) then failed to find it.
 *
 * Build (in a desktop session):
 *   gcc cwd-test.c -o cwd-test $(pkg-config --cflags --libs sdl2)
 * Run from a directory other than the one cwd-test is in, without TERM:
 *   cd /boot/home && env -u TERM /path/to/cwd-test [result file]
 * Prints (and writes to the result file, if given) the working directory
 * before and after SDL_Init(SDL_INIT_VIDEO), then PASS and exit 0 when it
 * did not change.
 */
#include <SDL.h>

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


int
main(int argc, char** argv)
{
	char before[PATH_MAX];
	char after[PATH_MAX];
	int ok;
	FILE* result = NULL;

	if (argc > 1)
		result = fopen(argv[1], "w");

	if (getcwd(before, sizeof(before)) == NULL) {
		printf("FAIL: getcwd\n");
		return 1;
	}
	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		printf("FAIL: SDL_Init: %s\n", SDL_GetError());
		return 1;
	}
	if (getcwd(after, sizeof(after)) == NULL)
		strcpy(after, "(getcwd failed)");
	SDL_Quit();

	ok = strcmp(before, after) == 0;
	printf("TERM: %s\nbefore SDL_Init: %s\nafter SDL_Init: %s\n%s\n",
		getenv("TERM") ? getenv("TERM") : "(unset)", before, after,
		ok ? "PASS" : "FAIL");
	if (result != NULL) {
		fprintf(result, "TERM: %s\nbefore SDL_Init: %s\nafter SDL_Init: %s\n"
			"%s\n", getenv("TERM") ? getenv("TERM") : "(unset)", before,
			after, ok ? "PASS" : "FAIL");
		fclose(result);
	}
	return ok ? 0 : 1;
}
