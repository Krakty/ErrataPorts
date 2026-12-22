// SPDX-License-Identifier: MIT
//
// HaikuPorts issue #13043: Drawterm's window shows the desktop behind it.
// window_contents <screenshot.png> <left> <top> <right> <bottom>
// Loads a "screenshot -s" capture and compares the pixels inside the given
// window content rectangle with the desktop colour (the top left pixel of
// the screen). Fails when most of the window shows the desktop colour, which
// is what a window whose content is drawn transparent looks like.
#include <Application.h>
#include <Bitmap.h>
#include <TranslationUtils.h>

#include <stdio.h>
#include <stdlib.h>


int
main(int argc, char** argv)
{
	if (argc != 6) {
		fprintf(stderr, "usage: %s <png> <left> <top> <right> <bottom>\n",
			argv[0]);
		return 2;
	}
	// The translators need a BApplication.
	BApplication app("application/x-vnd.test-window-contents");
	BBitmap* shot = BTranslationUtils::GetBitmapFile(argv[1]);
	if (shot == NULL || shot->ColorSpace() != B_RGBA32
			&& shot->ColorSpace() != B_RGB32) {
		fprintf(stderr, "cannot load %s as a 32 bit bitmap (%#x)\n", argv[1],
			shot != NULL ? (unsigned)shot->ColorSpace() : 0u);
		return 2;
	}
	int32 left = atoi(argv[2]), top = atoi(argv[3]);
	int32 right = atoi(argv[4]), bottom = atoi(argv[5]);
	BRect bounds = shot->Bounds();
	if (left < 0 || top < 0 || right > bounds.right || bottom > bounds.bottom
			|| left >= right || top >= bottom) {
		fprintf(stderr, "rectangle outside the screenshot\n");
		return 2;
	}

	const uint8* bits = (const uint8*)shot->Bits();
	int32 bpr = shot->BytesPerRow();
	uint32 desktop = *(const uint32*)bits & 0x00ffffff;

	int64 total = 0, asDesktop = 0;
	for (int32 y = top; y <= bottom; y++) {
		const uint32* row = (const uint32*)(bits + y * bpr);
		for (int32 x = left; x <= right; x++) {
			total++;
			if ((row[x] & 0x00ffffff) == desktop)
				asDesktop++;
		}
	}
	int percent = (int)(asDesktop * 100 / total);
	printf("desktop colour %06x covers %d%% of the window contents\n",
		(unsigned)desktop, percent);
	if (percent > 50) {
		printf("FAIL: the window shows the desktop behind it\n");
		return 1;
	}
	printf("PASS\n");
	return 0;
}
