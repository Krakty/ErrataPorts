/*
 * Fractional mouse wheel deltas must reach SDL as they are.
 *
 * Haiku's B_MOUSE_WHEEL_CHANGED carries float deltas (be:wheel_delta_x/y);
 * the Haiku backend cast them to int, so a 0.5 step (high resolution wheels,
 * touchpads, tablets) was lost and 1.5 became 1.
 *
 * Build (in a desktop session):
 *   g++ fractional-wheel-test.cc -o fractional-wheel-test \
 *       $(pkg-config --cflags --libs sdl3) -lbe
 * Prints PASS and exits 0 when the wheel events SDL reports carry the
 * fractional deltas that were posted to the window.
 */
#include <SDL3/SDL.h>

#include <Application.h>
#include <Message.h>
#include <Window.h>

#include <math.h>
#include <stdio.h>


struct Step {
	float x, y;
};

static const Step kSteps[] = { { 0.5f, 0.25f }, { 0.0f, 1.5f }, { -0.75f, 0.0f } };
static const int kStepCount = sizeof(kSteps) / sizeof(kSteps[0]);


static bool
post_wheel(float x, float y)
{
	if (be_app == NULL || !be_app->Lock())
		return false;
	BWindow* window = be_app->WindowAt(0);
	be_app->Unlock();
	if (window == NULL)
		return false;

	BMessage wheel(B_MOUSE_WHEEL_CHANGED);
	wheel.AddInt64("when", system_time());
	wheel.AddFloat("be:wheel_delta_x", x);
	wheel.AddFloat("be:wheel_delta_y", y);
	return window->PostMessage(&wheel) == B_OK;
}


int
main()
{
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		printf("FAIL: SDL_Init: %s\n", SDL_GetError());
		return 1;
	}
	SDL_Window* window = SDL_CreateWindow("fractional wheel", 200, 150, 0);
	if (window == NULL) {
		printf("FAIL: SDL_CreateWindow: %s\n", SDL_GetError());
		return 1;
	}

	int failures = 0;
	for (int i = 0; i < kStepCount; i++) {
		if (!post_wheel(kSteps[i].x, kSteps[i].y)) {
			printf("FAIL: could not post the wheel message\n");
			return 1;
		}

		bool seen = false;
		Uint64 end = SDL_GetTicks() + 3000;
		while (!seen && SDL_GetTicks() < end) {
			SDL_Event event;
			if (!SDL_WaitEventTimeout(&event, 100))
				continue;
			if (event.type != SDL_EVENT_MOUSE_WHEEL)
				continue;
			seen = true;
			// Haiku: positive y scrolls down; SDL: positive y is away from
			// the user.
			float wantX = kSteps[i].x;
			float wantY = -kSteps[i].y;
			bool ok = fabsf(event.wheel.x - wantX) < 0.001f
				&& fabsf(event.wheel.y - wantY) < 0.001f;
			printf("%s: posted (%g, %g), SDL wheel (%g, %g)\n",
				ok ? "ok" : "WRONG", kSteps[i].x, kSteps[i].y,
				event.wheel.x, event.wheel.y);
			if (!ok)
				failures++;
		}
		if (!seen) {
			printf("MISSING: posted (%g, %g), no SDL wheel event\n",
				kSteps[i].x, kSteps[i].y);
			failures++;
		}
	}

	SDL_DestroyWindow(window);
	SDL_Quit();
	printf("%s\n", failures == 0 ? "PASS" : "FAIL");
	return failures == 0 ? 0 : 1;
}
