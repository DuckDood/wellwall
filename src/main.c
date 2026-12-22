#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

#include <glad/gl.h>

#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

typedef struct {
	float x, y;
	uint32_t color;
	float radius;
	float mass;
} well;

struct progstate {
	SDL_Window *window;
	SDL_GLContext gl_context;
	float cam_x;
	float cam_y;

	float zoom;

	float hold_pos_x;
	float hold_pos_y;


	bool holding;
	int well_hold_index;

	well *wells;
	int well_count;
};

uint32_t pack_color32(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
	return (uint32_t)0 | (uint32_t)r << 24 | (uint32_t)g << 16 | (uint32_t)b << 8 | (uint32_t)a;
}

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

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);


	state->window = SDL_CreateWindow("wellwall", 800, 600, SDL_WINDOW_OPENGL);
	if(state->window == NULL) {
		fprintf(stderr, "Failed to create SDL3 window: %s", SDL_GetError());
		goto terminate;
	}
	
	state->gl_context = SDL_GL_CreateContext(state->window);

	gladLoadGL(SDL_GL_GetProcAddress);

	state->cam_x = 0;
	state->cam_y = 0;
	state->holding = false;

	state->zoom = 1;

	state->well_count = 3;
	state->wells = malloc(state->well_count * sizeof(well));

	memcpy(state->wells, (well[]){
		(well){
			0.2, 0.2,
			pack_color32(255, 127, 127, 255),
			0.1,
			1
		},
		(well){
			-0.5, -0.6,
			pack_color32(255, 255, 127, 255),
			0.1,
			1
		},
		(well){
			-0.5, 0.6,
			pack_color32(127, 255, 255, 255),
			0.1,
			1
		}
	}, 3 * sizeof(well));

	return SDL_APP_CONTINUE;


	terminate:
	fprintf(stderr, "\n");
	fflush(stderr);
	return SDL_APP_FAILURE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
	struct progstate *state = appstate;
	if(state == NULL) return;

	SDL_DestroyWindow(state->window);
	SDL_Quit();
	free(appstate);
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
	struct progstate *state = appstate;

	switch(event->type) {
		case SDL_EVENT_QUIT:
			return SDL_APP_SUCCESS;
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			{

				float mouse_x, mouse_y;
				SDL_GetMouseState(&mouse_x, &mouse_y);
				float mouse_world_space_x = (mouse_x / 800 * 2 - 1) * state->zoom + state->cam_x;
				float mouse_world_space_y = (mouse_y / 600 * 2 - 1) * state->zoom + state->cam_y;

				state->well_hold_index = -1;
				for(int i = 0; i < state->well_count; ++i) {
					float rel_pos_x = state->wells[i].x - mouse_world_space_x;
					float rel_pos_y = state->wells[i].y - mouse_world_space_y;
					if(rel_pos_x * rel_pos_x + rel_pos_y * rel_pos_y < 0.1 * 0.1) {
						state->well_hold_index = i;
						break;
					}
				}
				if(state->well_hold_index == -1) {
					state->hold_pos_x = mouse_world_space_x;
					state->hold_pos_y = mouse_world_space_y;
				} else {
					state->hold_pos_x = mouse_world_space_x - state->wells[state->well_hold_index].x;
					state->hold_pos_y = mouse_world_space_y - state->wells[state->well_hold_index].y;
				}
				state->holding = true;
			}
			break;
		case SDL_EVENT_MOUSE_BUTTON_UP:
			{
				state->holding = false;
			}
			break;
		case SDL_EVENT_MOUSE_WHEEL:
			{
				if(event->wheel.y > 0) {
				state->zoom /= 1 + fabs(event->wheel.y) / 3;
				} else {
				state->zoom *= 1 + fabs(event->wheel.y) / 3;
				}
			}
			break;
		case SDL_EVENT_MOUSE_MOTION:
			{
				float mouse_x, mouse_y;
				SDL_GetMouseState(&mouse_x, &mouse_y);
				if(state->holding) {
					if(state->well_hold_index == -1) {
						state->cam_x = state->hold_pos_x - (mouse_x / 800 * 2 - 1) * state->zoom;
						state->cam_y = state->hold_pos_y - (mouse_y / 600 * 2 - 1) * state->zoom;
					} else {
						state->wells[state->well_hold_index].x =  (mouse_x / 800 * 2 - 1) * state->zoom - state->hold_pos_x + state->cam_x;
						state->wells[state->well_hold_index].y =  (mouse_y / 600 * 2 - 1) * state->zoom - state->hold_pos_y + state->cam_y;
					}
				}
			}
			break;
	}

	return SDL_APP_CONTINUE;
}


void draw_circle(float x, float y, int width, int height, float radius, uint32_t *pixels, int pitch, uint32_t color) {
	float inv_aspect_ratio = (float)height / width;

	//x *= inv_aspect_ratio;

	int min_x = fmax(((x-radius * inv_aspect_ratio) * 0.5 + 0.5) * width, 0);
	int max_x = fmin(((x+radius * inv_aspect_ratio) * 0.5 + 0.5) * width, width-1);

	int min_y = fmax(((y-radius) * 0.5 + 0.5) * height, 0);
	int max_y = fmin(((y+radius) * 0.5 + 0.5) * height, height-1);

	for(int bounding_y = min_y; bounding_y <= max_y; ++bounding_y) {
		for(int bounding_x = min_x; bounding_x <= max_x; ++bounding_x) {
			float uv_x = ((bounding_x + 0.5) / width * 2 - 1);
			float uv_y = (bounding_y + 0.5) / height * 2 - 1;
			float rel_x = (uv_x - x) / inv_aspect_ratio;
			float rel_y = uv_y - y;
			float dist = rel_x * rel_x + rel_y * rel_y;
			if(dist < radius*radius) {
				pixels[bounding_y * pitch/4 + bounding_x] = color;
			}
		}
	}
}

SDL_AppResult SDL_AppIterate(void *appstate) {
	struct progstate *state = appstate;


	/*uint32_t *pixels;
	int pitch;
	SDL_LockTexture(state->screen_texture, NULL, (void**)&pixels, &pitch);
	int pitch32 = pitch/4;
	float width = state->screen_texture->w;
	float height = state->screen_texture->h;
	float aspect_ratio = width / height;

	for(int y = 0; y < height; ++y) {
		for(int x = 0; x < width; ++x) {
			float ndc_x = (x / width * 2 - 1) * aspect_ratio;
			float ndc_y = y / height * 2 - 1;

			float pixel_pos_x = ndc_x * state->zoom + state->cam_x * aspect_ratio;
			float pixel_pos_y = ndc_y * state->zoom + state->cam_y;
			int well_index = -1;
			float vel_x = 0;
			float vel_y = 0;
			for(int step = 0; step < 1000; ++step) {
				float closest = INFINITY;
				bool out = false;
				for(int i = 0; i < state->well_count; ++i) {
					float rel_pos_x = (pixel_pos_x - state->wells[i].x * aspect_ratio);
					float rel_pos_y = pixel_pos_y - state->wells[i].y;
					float dist = sqrt(rel_pos_x * rel_pos_x + rel_pos_y * rel_pos_y);

					vel_x -= rel_pos_x / dist / (dist) * 0.00005 * state->wells[i].mass;
					vel_y -= rel_pos_y / dist / (dist) * 0.00005 * state->wells[i].mass;
					if(dist < closest && dist < state->wells[i].radius) {
						well_index = i;
						out = true;
						break;
					}
				}
				if(out) break;

				pixel_pos_x += vel_x;
				pixel_pos_y += vel_y;
				vel_x *= 0.999;
				vel_y *= 0.999;
			}

			if(well_index >= 0) {
				pixels[y * pitch32 + x] = state->wells[well_index].color;
			} else {
				pixels[y * pitch32 + x] = pack_color32(0, 0, 0, 255);
			}
			
			//pixels[y * pitch32 + x] = pack_color32(fabs(ndc_x + state->cam_x * aspect_ratio) * 255, fabs(ndc_y + state->cam_y) * 255, 0, 255);
		}
	}

	for(int i = 0; i < state->well_count; ++i) {
		draw_circle(state->wells[i].x / state->zoom - state->cam_x / state->zoom, state->wells[i].y / state->zoom - state->cam_y / state->zoom, width, height, 0.06, pixels, pitch, pack_color32(255, 255, 255, 255));
		draw_circle(state->wells[i].x / state->zoom - state->cam_x / state->zoom, state->wells[i].y / state->zoom - state->cam_y / state->zoom, width, height, 0.04, pixels, pitch, state->wells[i].color);
	}

	//draw_circle(well1.x - state->cam_x, well1.y - state->cam_y, 0.06, pixels, pitch, pack_color32(255, 255, 255, 255));
	//draw_circle(well1.x - state->cam_x, well1.y - state->cam_y, 0.04, pixels, pitch, well1.color);

	//draw_circle(well2.x - state->cam_x, well2.y - state->cam_y, 0.06, pixels, pitch, pack_color32(255, 255, 255, 255));
	//draw_circle(well2.x - state->cam_x, well2.y - state->cam_y, 0.04, pixels, pitch, well2.color);
	

	SDL_UnlockTexture(state->screen_texture);
	SDL_RenderClear(state->renderer);
	SDL_RenderTexture(state->renderer, state->screen_texture, NULL, NULL);
	SDL_RenderPresent(state->renderer);*/

	glClearColor(1, 1, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);
	SDL_GL_SwapWindow(state->window);
	return SDL_APP_CONTINUE;
}
