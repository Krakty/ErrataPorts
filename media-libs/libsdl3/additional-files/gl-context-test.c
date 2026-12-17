/* Regression test for SDL3 OpenGL context deletion on Haiku (the SDL3
 * counterpart of haikuports#4472).
 *
 * Opens a main GL window and N times a secondary GL window with its own
 * context, renders into both, then destroys the secondary context and
 * window. HAIKU_GL_DestroyContext() only detached the BGLView from a window
 * that still existed and never deleted it, so the view leaked with its
 * reference to libGL's shared BGLView display, and the program crashed at
 * exit in that static object ("deleting referenceable object ... with
 * reference count (N+1)"). Lagrange crashed that way when it was quit after
 * its Preferences window had been opened.
 *
 * Build and run on Haiku (needs a desktop session):
 *   gcc gl-context-test.c -o gl-context-test $(pkg-config --cflags --libs sdl3) -lGL
 *   ./gl-context-test 20 && echo PASS
 * (a crash at exit makes the debugger take over instead of exiting with 0)
 */
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>

static void draw(SDL_Window* w, SDL_GLContext c, float r, float g, float b)
{
	if (!SDL_GL_MakeCurrent(w, c))
		printf("MakeCurrent failed: %s\n", SDL_GetError());
	glClearColor(r, g, b, 1);
	glClear(GL_COLOR_BUFFER_BIT);
	SDL_GL_SwapWindow(w);
}

int main(int argc, char** argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	int n = argc > 1 ? atoi(argv[1]) : 5;
	if (!SDL_Init(SDL_INIT_VIDEO)) {
		printf("SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}
	SDL_Window* mainWindow = SDL_CreateWindow("sdl3 gl main", 320, 240,
		SDL_WINDOW_OPENGL);
	SDL_GLContext mainContext = mainWindow != NULL
		? SDL_GL_CreateContext(mainWindow) : NULL;
	if (mainWindow == NULL || mainContext == NULL) {
		printf("create failed: %s\n", SDL_GetError());
		return 1;
	}
	printf("GL_RENDERER %s\n", glGetString(GL_RENDERER));
	for (int i = 0; i < n; i++) {
		SDL_Window* w = SDL_CreateWindow("sdl3 gl secondary", 200, 150,
			SDL_WINDOW_OPENGL);
		SDL_GLContext c = w != NULL ? SDL_GL_CreateContext(w) : NULL;
		if (w == NULL || c == NULL) {
			printf("secondary %d failed: %s\n", i, SDL_GetError());
			return 1;
		}
		for (int f = 0; f < 3; f++) {
			SDL_Event e;
			while (SDL_PollEvent(&e)) {
			}
			draw(w, c, 0, 1, 0);
			draw(mainWindow, mainContext, 1, 0, 0);
		}
		SDL_GL_DestroyContext(c);
		SDL_DestroyWindow(w);
		/* the main context must still be usable */
		draw(mainWindow, mainContext, 0, 0, 1);
		if (i % 10 == 0)
			printf("iteration %d ok\n", i);
	}
	SDL_GL_DestroyContext(mainContext);
	SDL_DestroyWindow(mainWindow);
	SDL_Quit();
	printf("done\n");
	return 0;
}
