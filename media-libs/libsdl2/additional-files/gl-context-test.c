/* Regression test for haikuports#4472 (SDL2 OpenGL context management).
 *
 * "multi N": open a main GL window and N times open a secondary GL window
 * with its own context, render into both, then delete the secondary context
 * and window. Before the fix, HAIKU_GL_DeleteContext() leaked the BGLView,
 * and the program crashed at exit in libGL's static BGLView::Display
 * ("deleting referenceable object ... with reference count (N+1)").
 * "show N": one red GL window for N seconds (check it with a screenshot).
 *
 * Build and run on Haiku (needs a desktop session):
 *   gcc gl-context-test.c -o gl-context-test $(pkg-config --cflags --libs sdl2) -lGL
 *   ./gl-context-test multi 20 && echo PASS
 */
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void draw(SDL_Window* w, SDL_GLContext c, float r, float g, float b)
{
	if (SDL_GL_MakeCurrent(w, c) != 0)
		printf("MakeCurrent failed: %s\n", SDL_GetError());
	glClearColor(r, g, b, 1);
	glClear(GL_COLOR_BUFFER_BIT);
	SDL_GL_SwapWindow(w);
}

int main(int argc, char** argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	const char* mode = argc > 1 ? argv[1] : "show";
	int n = argc > 2 ? atoi(argv[2]) : 5;
	SDL_Init(SDL_INIT_VIDEO);
	SDL_Window* main_w = SDL_CreateWindow("sdlgl main", 100, 100, 320, 240,
		SDL_WINDOW_OPENGL);
	SDL_GLContext main_c = SDL_GL_CreateContext(main_w);
	if (!main_w || !main_c) { printf("create failed: %s\n", SDL_GetError()); return 1; }
	printf("GL_RENDERER %s\n", glGetString(GL_RENDERER));
	if (strcmp(mode, "show") == 0) {
		for (int i = 0; i < n * 20; i++) {
			SDL_Event e; while (SDL_PollEvent(&e)) {}
			draw(main_w, main_c, 1, 0, 0);
			SDL_Delay(50);
		}
	} else {
		for (int i = 0; i < n; i++) {
			SDL_Window* w = SDL_CreateWindow("sdlgl secondary", 500, 100, 200, 150,
				SDL_WINDOW_OPENGL);
			SDL_GLContext c = SDL_GL_CreateContext(w);
			if (!w || !c) { printf("secondary %d failed: %s\n", i, SDL_GetError()); return 1; }
			for (int f = 0; f < 3; f++) {
				SDL_Event e; while (SDL_PollEvent(&e)) {}
				draw(w, c, 0, 1, 0);
				draw(main_w, main_c, 1, 0, 0);
			}
			if (SDL_GL_GetCurrentContext() != main_c)
				printf("iteration %d: current context is not the main one\n", i);
			SDL_GL_DeleteContext(c);
			SDL_DestroyWindow(w);
			/* main context must still be usable after the secondary is gone */
			draw(main_w, main_c, 0, 0, 1);
			if (i % 10 == 0) printf("iteration %d ok\n", i);
		}
	}
	SDL_GL_DeleteContext(main_c);
	SDL_DestroyWindow(main_w);
	SDL_Quit();
	printf("done\n");
	return 0;
}
