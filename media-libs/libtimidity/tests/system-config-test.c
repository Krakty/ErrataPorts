/*
 * SPDX-License-Identifier: MIT
 *
 * HaikuPorts issue 10275: libtimidity (and programs that bundle it, such as
 * uHexen2) found no timidity.cfg on Haiku, so MIDI music never played.
 *
 * Checks:
 *  1. /etc/timidity/timidity.cfg exists (searched by uHexen2, SDL_mixer and
 *     others; /etc is /boot/system/settings/etc).
 *  2. mid_init(NULL), i.e. libtimidity's built-in default, succeeds from a
 *     directory that has no timidity.cfg of its own.
 *  3. A small in-memory MIDI song renders non-silent audio, so the config
 *     really points at the installed patches.
 *
 * Build: gcc system-config-test.c -o system-config-test -ltimidity
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <timidity.h>

static unsigned char sMidi[] = {
	'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96,
	'M', 'T', 'r', 'k', 0, 0, 0, 16,
	0x00, 0xc0, 0x00,			/* program change: piano */
	0x00, 0x90, 0x3c, 0x64,		/* note on C4 */
	0x60, 0x80, 0x3c, 0x40,		/* note off after 96 ticks */
	0x00, 0xff, 0x2f, 0x00		/* end of track */
};

int
main(void)
{
	int failures = 0;
	const char* etcConfig = "/etc/timidity/timidity.cfg";

	if (access(etcConfig, R_OK) != 0) {
		printf("FAIL: %s is missing\n", etcConfig);
		failures++;
	} else
		printf("ok: %s exists\n", etcConfig);

	/* make sure a timidity.cfg in the working directory can't help */
	if (chdir("/") != 0)
		return 2;

	if (mid_init(NULL) != 0) {
		printf("FAIL: mid_init(NULL) found no configuration\n");
		return 1;
	}
	printf("ok: mid_init(NULL) succeeded\n");

	MidIStream* stream = mid_istream_open_mem(sMidi, sizeof(sMidi));
	MidSongOptions options;
	memset(&options, 0, sizeof(options));
	options.rate = 22050;
	options.format = MID_AUDIO_S16LSB;
	options.channels = 2;
	options.buffer_size = 4096;
	MidSong* song = stream != NULL ? mid_song_load(stream, &options) : NULL;
	if (stream != NULL)
		mid_istream_close(stream);
	if (song == NULL) {
		printf("FAIL: could not load the test song\n");
		mid_exit();
		return 1;
	}

	mid_song_start(song);
	static short buffer[22050 * 2];
	size_t total = 0, bytes;
	int peak = 0;
	while ((bytes = mid_song_read_wave(song, (sint8*)buffer,
			sizeof(buffer))) > 0) {
		size_t i;
		for (i = 0; i < bytes / 2; i++) {
			int v = abs(buffer[i]);
			if (v > peak)
				peak = v;
		}
		total += bytes;
	}
	mid_song_free(song);
	mid_exit();

	if (peak == 0) {
		printf("FAIL: rendered %zu bytes of silence (no patches loaded)\n",
			total);
		failures++;
	} else
		printf("ok: rendered %zu bytes, peak %d\n", total, peak);

	printf("%s\n", failures == 0 ? "PASS" : "FAIL");
	return failures == 0 ? 0 : 1;
}
