/*
 * SPDX-License-Identifier: MIT
 *
 * HaikuPorts issue 2355: GStreamer (and every other glib user) kept its
 * cache under ~/.cache because g_get_user_cache_dir() had no Haiku case.
 * Without XDG_CACHE_HOME it must return B_USER_CACHE_DIRECTORY
 * (~/config/cache); XDG_CACHE_HOME must still override it.
 *
 * Build: gcc user-cache-dir-test.c -o user-cache-dir-test \
 *		$(pkg-config --cflags --libs glib-2.0) -lbe
 * Run:   ./user-cache-dir-test         (checks the default)
 *        XDG_CACHE_HOME=/x ./user-cache-dir-test   (checks the override)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <FindDirectory.h>
#include <glib.h>

int
main(void)
{
	const char* env = getenv("XDG_CACHE_HOME");
	const char* dir = g_get_user_cache_dir();
	char expected[B_PATH_NAME_LENGTH];

	if (env != NULL && env[0] != '\0') {
		snprintf(expected, sizeof(expected), "%s", env);
	} else if (find_directory(B_USER_CACHE_DIRECTORY, -1, false, expected,
			sizeof(expected)) != B_OK) {
		printf("FAIL: find_directory(B_USER_CACHE_DIRECTORY) failed\n");
		return 2;
	}

	printf("XDG_CACHE_HOME=%s\ng_get_user_cache_dir()=%s\nexpected=%s\n",
		env != NULL ? env : "(unset)", dir, expected);
	if (strcmp(dir, expected) != 0) {
		printf("FAIL\n");
		return 1;
	}
	printf("PASS\n");
	return 0;
}
