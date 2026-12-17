/*
 * Copyright 2026, Haiku, Inc. All rights reserved.
 * Distributed under the terms of the MIT License.
 *
 * HaikuPorts issue #12631: SDL2 on Haiku never reports key repeat.
 * While a key is held, app_server sends further B_KEY_DOWN messages (with a
 * "be:key_repeat" count); SDL2's Haiku backend dropped every B_KEY_DOWN for a
 * key it already had as pressed, so applications got neither repeated
 * SDL_KEYDOWN events (repeat = 1) nor repeated SDL_TEXTINPUT.
 *
 * The test opens an SDL window and posts a key press of 'a' followed by two
 * repeats and the release to that window, as app_server does, then counts the
 * SDL events. With "live <seconds>" it instead counts the events of real
 * keyboard input for that long (hold a key in the window).
 *
 * Build: g++ -o sdl2_key_repeat_test sdl2_key_repeat_test.cpp -lSDL2 -lbe
 */

#include <Application.h>
#include <Message.h>
#include <OS.h>
#include <Window.h>

#include <SDL2/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static void
post_key(BWindow* window, uint32 what, int32 repeat)
{
	BMessage message(what);
	message.AddInt64("when", system_time());
	message.AddInt32("key", 0x3c);		// raw key code of 'A'
	message.AddInt32("modifiers", 0);
	message.AddInt32("raw_char", 'a');
	message.AddInt8("byte", 'a');
	message.AddString("bytes", "a");
	if (repeat > 0)
		message.AddInt32("be:key_repeat", repeat);
	window->PostMessage(&message);
}


int
main(int argc, char** argv)
{
	bool live = argc > 1 && strcmp(argv[1], "live") == 0;
	int seconds = argc > 2 ? atoi(argv[2]) : 5;

	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
		return 2;
	}
	SDL_Window* sdlWindow = SDL_CreateWindow("key repeat test",
		100, 100, 200, 100, SDL_WINDOW_SHOWN);
	if (sdlWindow == NULL) {
		fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
		return 2;
	}
	SDL_StartTextInput();

	int keyDown = 0, keyRepeat = 0, keyUp = 0, text = 0;
	Uint32 start = SDL_GetTicks();
	bool posted = false;
	while (SDL_GetTicks() - start < (Uint32)(live ? seconds * 1000 : 1500)) {
		if (!live && !posted && SDL_GetTicks() - start > 300) {
			BWindow* window = be_app->WindowAt(0);
			if (window == NULL) {
				fprintf(stderr, "no BWindow\n");
				return 2;
			}
			post_key(window, B_KEY_DOWN, 0);
			post_key(window, B_KEY_DOWN, 1);
			post_key(window, B_KEY_DOWN, 2);
			post_key(window, B_KEY_UP, 0);
			posted = true;
		}
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			switch (event.type) {
				case SDL_KEYDOWN:
					keyDown++;
					if (event.key.repeat)
						keyRepeat++;
					break;
				case SDL_KEYUP:
					keyUp++;
					break;
				case SDL_TEXTINPUT:
					text++;
					break;
			}
		}
		SDL_Delay(10);
	}

	printf("SDL_KEYDOWN %d (repeat %d), SDL_KEYUP %d, SDL_TEXTINPUT %d\n",
		keyDown, keyRepeat, keyUp, text);
	SDL_DestroyWindow(sdlWindow);
	SDL_Quit();

	if (live)
		return keyRepeat > 0 ? 0 : 1;
	bool pass = keyDown == 3 && keyRepeat == 2 && keyUp == 1 && text == 3;
	printf("%s\n", pass ? "PASS" : "FAIL (expected 3 key downs, 2 of them "
		"repeats, 1 key up, 3 text inputs)");
	return pass ? 0 : 1;
}
