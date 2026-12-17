/*
 * Copyright 2026, Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 *
 * HaikuPorts issue #15183: with Mesa 26 / libglvnd's BGLView, 3D Pipes,
 * Dark City, Lava Lamp, Starfield and ZX LOAD showed a plain white or black
 * view. Runs a screen saver add-on in a window for a few seconds (as the
 * ScreenSaver preflet's preview does), then checks that its view on screen
 * is not one plain colour.
 *
 * Build: g++ -o ssaver_run ssaver_run.cpp -lbe -lscreensaver -ltranslation
 * Usage: ssaver_run <add-on path> [seconds]   (needs a desktop session)
 * run-tests.sh runs it for every screen saver of the package.
 */
#include <Application.h>
#include <Bitmap.h>
#include <OS.h>
#include <Screen.h>
#include <TranslationUtils.h>
#include <unistd.h>
#include <ScreenSaver.h>
#include <View.h>
#include <Window.h>
#include <image.h>
#include <stdio.h>
#include <stdlib.h>

typedef BScreenSaver* (*instantiate_func)(BMessage*, image_id);

static BScreenSaver* sSaver;
static int32 sFrames;

class SaverView : public BView {
public:
	SaverView(BRect frame) : BView(frame, "saver", B_FOLLOW_ALL, B_WILL_DRAW) {}
	void AttachedToWindow() override
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		status_t st = sSaver->StartSaver(this, false);
		printf("StartSaver: %s\n", strerror(st));
		fflush(stdout);
		fThread = spawn_thread(_Loop, "saver loop", B_NORMAL_PRIORITY, this);
		resume_thread(fThread);
	}
	static int32 _Loop(void* data)
	{
		SaverView* view = (SaverView*)data;
		int32 frame = 0;
		while (true) {
			bigtime_t tick = sSaver->TickSize();
			snooze(tick > 0 ? tick : 50000);
			if (!view->LockLooper())
				break;
			sSaver->Draw(view, frame++);
			view->Sync();
			view->UnlockLooper();
			atomic_add(&sFrames, 1);
		}
		return 0;
	}
	thread_id fThread;
};

int
main(int argc, char** argv)
{
	if (argc < 2)
		return 2;
	int seconds = argc > 2 ? atoi(argv[2]) : 5;
	BApplication app("application/x-vnd.test-ssaver-run");
	image_id image = load_add_on(argv[1]);
	if (image < 0) {
		printf("FAIL: load_add_on: %s\n", strerror(image));
		return 1;
	}
	instantiate_func instantiate;
	if (get_image_symbol(image, "instantiate_screen_saver", B_SYMBOL_TYPE_TEXT,
			(void**)&instantiate) != B_OK) {
		printf("FAIL: no instantiate_screen_saver\n");
		return 1;
	}
	BMessage settings;
	sSaver = instantiate(&settings, image);
	if (sSaver == NULL || sSaver->InitCheck() != B_OK) {
		printf("FAIL: InitCheck: %s\n",
			sSaver ? strerror(sSaver->InitCheck()) : "NULL");
		return 1;
	}
	BWindow* window = new BWindow(BRect(50, 50, 690, 530), argv[1],
		B_TITLED_WINDOW, B_NOT_RESIZABLE | B_QUIT_ON_WINDOW_CLOSE);
	window->AddChild(new SaverView(window->Bounds()));
	window->Show();
	snooze(seconds * 1000000LL);
	printf("frames drawn in %d s: %d\n", seconds, (int)sFrames);

	// What is on screen in the saver's view? A saver whose frames never
	// reach the screen leaves it in one plain colour.
	BRect frame;
	if (window->Lock()) {
		frame = window->ChildAt(0)->ConvertToScreen(
			window->ChildAt(0)->Bounds());
		window->Unlock();
	}
	// (BScreen::ReadBitmap() returned stale content here, so go through
	// the screenshot tool, as a user would look at the screen)
	char shotPath[64];
	snprintf(shotPath, sizeof(shotPath), "/boot/home/ssaver_run-%d.png",
		(int)getpid());
	char command[128];
	snprintf(command, sizeof(command), "screenshot -s %s", shotPath);
	BBitmap* screenShot = system(command) == 0
		? BTranslationUtils::GetBitmapFile(shotPath) : NULL;
	unlink(shotPath);
	int32 colors = 0;
	if (screenShot != NULL && screenShot->ColorSpace() == B_RGB32
		|| screenShot != NULL && screenShot->ColorSpace() == B_RGBA32) {
		BBitmap& shot = *screenShot;
		// count distinct colours inside the view (inset by a few pixels),
		// up to 16
		uint32 seen[16];
		uint8* bits = (uint8*)shot.Bits();
		for (int32 y = (int32)frame.top + 4;
				y < (int32)frame.bottom - 4 && colors < 16; y += 2) {
			uint32* row = (uint32*)(bits + y * shot.BytesPerRow());
			for (int32 x = (int32)frame.left + 4;
					x < (int32)frame.right - 4 && colors < 16; x += 2) {
				uint32 c = row[x] & 0xffffff;
				bool known = false;
				for (int32 i = 0; i < colors; i++)
					known |= seen[i] == c;
				if (!known)
					seen[colors++] = c;
			}
		}
	}
	bool ok = sFrames > 0 && colors > 1;
	printf("distinct colours on screen: %s%d\n", colors >= 16 ? ">=" : "",
		(int)colors);
	printf("%s\n", ok ? "PASS" : "FAIL: nothing rendered");
	fflush(stdout);
	_exit(ok ? 0 : 1);
}
