#include <stdio.h>
#include <stdlib.h>

#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

struct progstate {
	SDL_Window *window;
	SDL_Renderer *renderer;
};

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {
	*appstate = calloc(1, sizeof(struct progstate));
	if(*appstate == NULL) {
		fprintf(stderr, "Failed to allocate memory for program state");
		goto terminate;
	}
	struct progstate *state = *appstate;

	if(!SDL_Init(SDL_INIT_VIDEO)) {
		fprintf(stderr, "Failed to initialize SDL3: %s", SDL_GetError());
		goto terminate;
	}

	if(!SDL_CreateWindowAndRenderer("wellwall", 800, 600, 0, &state->window, &state->renderer)) {
		fprintf(stderr, "Failed to create SDL3 window or renderer: %s", SDL_GetError());
		goto terminate;
	}

	return SDL_APP_SUCCESS;


	terminate:
	fprintf(stderr, "\n");
	fflush(stderr);
	return SDL_APP_FAILURE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
	struct progstate *state = appstate;
	if(state == NULL) return;

	SDL_DestroyRenderer(state->renderer);
	SDL_DestroyWindow(state->window);
	SDL_Quit();
	free(appstate);
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
	struct progstate *state = appstate;

	return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate) {
	struct progstate *state = appstate;

	return SDL_APP_CONTINUE;
}
