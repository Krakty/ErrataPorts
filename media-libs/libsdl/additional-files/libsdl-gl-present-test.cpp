/*
 * libsdl (1.2) OpenGL presentation test (HaikuPorts #4393 numptyphysics,
 * #3276 OpenArena: blank white GL window).
 *
 * Opens an SDL_OPENGL video mode, clears it to red and swaps a few times,
 * then reads the window's pixels back from the screen: the frame must be on
 * screen, not only in the GL back buffer. SDL_Quit() must give the GL lock
 * back in the thread that holds it (BGLView prints "UnlockGL is called from
 * wrong thread" otherwise; the TEST checks the output for it).
 *
 * Build: g++ -o libsdl-gl-present-test libsdl-gl-present-test.cpp \
 *            $(sdl-config --cflags --libs) -lGL -lbe
 * Exit status 0 = pass.
 */

#include <SDL.h>
#include <SDL_opengl.h>

#include <Application.h>
#include <Bitmap.h>
#include <Screen.h>
#include <Window.h>

#include <stdio.h>


static bool
window_frame(BRect& frame)
{
	for (int32 i = 0; i < be_app->CountWindows(); i++) {
		BWindow* window = be_app->WindowAt(i);
		if (window->Lock()) {
			frame = window->ConvertToScreen(window->Bounds());
			window->Unlock();
			return true;
		}
	}
	return false;
}


static int
check_screen(const char* what)
{
	BRect frame;
	if (!window_frame(frame)) {
		printf("FAIL %s: no SDL window\n", what);
		return 1;
	}
	BBitmap* bitmap = NULL;
	if (BScreen().GetBitmap(&bitmap, false, &frame) != B_OK
		|| bitmap == NULL) {
		printf("FAIL %s: cannot read the screen\n", what);
		return 1;
	}
	// count red pixels (B_RGB32: B, G, R, A)
	int32 width = bitmap->Bounds().IntegerWidth() + 1;
	int32 height = bitmap->Bounds().IntegerHeight() + 1;
	int32 red = 0;
	for (int32 y = 0; y < height; y++) {
		const uint8* row = (const uint8*)bitmap->Bits()
			+ y * bitmap->BytesPerRow();
		for (int32 x = 0; x < width; x++) {
			const uint8* p = row + x * 4;
			if (p[2] > 200 && p[1] < 50 && p[0] < 50)
				red++;
		}
	}
	delete bitmap;
	int32 percent = red * 100 / (width * height);
	printf("%s %s: %" B_PRId32 "%% of the window is red\n",
		percent >= 90 ? "OK" : "FAIL", what, percent);
	return percent >= 90 ? 0 : 1;
}


int
main(int argc, char** argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		printf("FAIL: SDL_Init: %s\n", SDL_GetError());
		return 1;
	}
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
	if (SDL_SetVideoMode(320, 240, 0, SDL_OPENGL) == NULL) {
		printf("FAIL: SDL_SetVideoMode: %s\n", SDL_GetError());
		return 1;
	}
	for (int i = 0; i < 20; i++) {
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
		}
		glViewport(0, 0, 320, 240);
		glClearColor(1, 0, 0, 1);
		glClear(GL_COLOR_BUFFER_BIT);
		SDL_GL_SwapBuffers();
		SDL_Delay(50);
	}
	SDL_Delay(300);
	int result = check_screen("SDL_GL_SwapBuffers()");
	SDL_Quit();
	printf("SDL_Quit() returned\n");
	return result;
}
