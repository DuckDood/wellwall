#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>

#ifndef __EMSCRIPTEN__
#include <glad/gl.h>
#else
#include <GLES3/gl3.h>
#endif



#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

typedef struct {
	float x, y;
	float radius;
	float mass;
	float r,g,b;
	int enabled;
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

	GLuint screen_tri_vao;
	GLuint quad_vao;


	GLuint program;
	GLuint well_program;

	GLuint well_buffer;

	int mode;

	float mandelbrot_r;
	float mandelbrot_g;
	float mandelbrot_b;

	int width;
	int height;

	bool take_screenshot;
};

GLuint create_program(const char *vert_shader_source, const char *frag_shader_source, const char *name) {
	GLuint program;
	GLuint frag_shader = glCreateShader(GL_FRAGMENT_SHADER);
	GLuint vert_shader = glCreateShader(GL_VERTEX_SHADER);

	glShaderSource(vert_shader, 1, &vert_shader_source, NULL);
	glCompileShader(vert_shader);
	int success;
	glGetShaderiv(vert_shader, GL_COMPILE_STATUS, &success);
	if(!success) {
		char info[1024];
		glGetShaderInfoLog(vert_shader, 1024, NULL, info);
		printf("error compiling %s vert shader:\n%s\n", name, info);
	}

	glShaderSource(frag_shader, 1, &frag_shader_source, NULL);
	glCompileShader(frag_shader);
	glGetShaderiv(frag_shader, GL_COMPILE_STATUS, &success);
	if(!success) {
		char info[1024];
		glGetShaderInfoLog(frag_shader, 1024, NULL, info);
		printf("error compiling %s frag shader:\n%s\n", name, info);
	}


	program = glCreateProgram();
	glAttachShader(program, vert_shader);
	glAttachShader(program, frag_shader);
	glLinkProgram(program);
	glDeleteShader(vert_shader);
	glDeleteShader(frag_shader);

	return program;
}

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

	srand(time(NULL));

	if(!SDL_Init(SDL_INIT_VIDEO)) {
		fprintf(stderr, "Failed to initialize SDL3: %s", SDL_GetError());
		goto terminate;
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);

	state->width = 800;
	state->height = 600;

	state->window = SDL_CreateWindow("wellwall", state->width, state->height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if(state->window == NULL) {
		fprintf(stderr, "Failed to create SDL3 window: %s", SDL_GetError());
		goto terminate;
	}
	
	state->gl_context = SDL_GL_CreateContext(state->window);
#ifndef __EMSCRIPTEN__
	gladLoadGL(SDL_GL_GetProcAddress);
#endif

	state->cam_x = 0;
	state->cam_y = 0;
	state->holding = false;

	state->zoom = 1;

	state->well_count = 3;
	state->wells = malloc(state->well_count * sizeof(well));

	state->mode = 0;

	state->take_screenshot = 0;

	memcpy(state->wells, (well[]){
		(well){
			0.2, 0.2,
			0.1,
			1,
			1, 0.5, 0.5,
			1
		},
		(well){
			-0.5, -0.6,
			0.1,
			1,
			1, 1, 0.5,
			1
		},
		(well){
			-0.5, 0.6,
			0.1,
			1,
			0.5, 1, 1,
			1
		}
	}, 3 * sizeof(well));

	glGenVertexArrays(1, &state->screen_tri_vao);
	glBindVertexArray(state->screen_tri_vao);
	GLuint tri_vbo;
	glGenBuffers(1, &tri_vbo);
	glBindBuffer(GL_ARRAY_BUFFER, tri_vbo);

	GLfloat tri_vertex_data[] = {
		-1, 4,
		4, 1,
		-1, -4,
	};
	glBufferData(GL_ARRAY_BUFFER, sizeof(tri_vertex_data), tri_vertex_data, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), (void*)0);
	glEnableVertexAttribArray(0);

	glGenVertexArrays(1, &state->quad_vao);
	glBindVertexArray(state->quad_vao);
	GLuint quad_vbo;
	glGenBuffers(1, &quad_vbo);
	glBindBuffer(GL_ARRAY_BUFFER, quad_vbo);

	GLfloat quad_vertex_data[] = {
		-1, 1,
		1, 1,
		-1, -1,

		1, 1,
		-1, -1,
		1, -1
	};
	glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertex_data), quad_vertex_data, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), (void*)0);
	glEnableVertexAttribArray(0);

	const char *vert_shader_source = (const char[]){
		#embed "main.vert"
		, '\0'
	};
	const char *frag_shader_source = (const char[]){
		#embed "main.frag"
		, '\0'
	};

	state->program = create_program(vert_shader_source, frag_shader_source, "screen");

	const char *vert_well_shader_source = (const char[]){
		#embed "well.vert"
		, '\0'
	};
	const char *frag_well_shader_source = (const char[]){
		#embed "well.frag"
		, '\0'
	};

	state->well_program = create_program(vert_well_shader_source, frag_well_shader_source, "well");


	glGenBuffers(1, &state->well_buffer);

	glBindBuffer(GL_UNIFORM_BUFFER, state->well_buffer);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(well)*32 + sizeof(int)*4, NULL, GL_DYNAMIC_DRAW);

	GLuint well_buffer_index = glGetUniformBlockIndex(state->program, "uWellData");
	glUniformBlockBinding(state->program, well_buffer_index, 0);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);

	glBindBufferBase(GL_UNIFORM_BUFFER, 0, state->well_buffer);


	state->mandelbrot_r = 0;
	state->mandelbrot_g = 3;
	state->mandelbrot_b = 5;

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
		case SDL_EVENT_WINDOW_RESIZED:
			state->width = event->window.data1;
			state->height = event->window.data2;
			glViewport(0, 0, state->width, state->height);
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			{
				float aspect_ratio = (float)state->width / state->height;
				float mouse_x, mouse_y;
				bool left_mouse = SDL_BUTTON_LMASK & SDL_GetMouseState(&mouse_x, &mouse_y);
				float mouse_world_space_x = (mouse_x / state->width * 2 - 1) * state->zoom + state->cam_x;
				float mouse_world_space_y = (((1-mouse_y / state->height) * 2 - 1) * state->zoom + state->cam_y);

				if(left_mouse) {
					state->well_hold_index = -1;
					for(int i = 0; i < state->well_count; ++i) {
						float rel_pos_x = state->wells[i].x / aspect_ratio - mouse_world_space_x;
						float rel_pos_y = state->wells[i].y - mouse_world_space_y;
						if(rel_pos_x * rel_pos_x + rel_pos_y * rel_pos_y < 0.06 * 0.06 * state->zoom * state->zoom) {
							state->well_hold_index = i;
							break;
						}
					}
					if(state->well_hold_index == -1) {
						state->hold_pos_x = mouse_world_space_x;
						state->hold_pos_y = mouse_world_space_y;
					} else {
						state->hold_pos_x = mouse_world_space_x - state->wells[state->well_hold_index].x / aspect_ratio;
						state->hold_pos_y = mouse_world_space_y - state->wells[state->well_hold_index].y;
					}
					state->holding = true;
				} else {
					int index = -1;

					for(int i = 0; i < state->well_count; ++i) {
						if(!state->wells[i].enabled) {
							index = i;
							break;
						}
					}
					if(index == -1) {
						state->wells = realloc(state->wells, ++state->well_count * sizeof(well));
						index = state->well_count-1;
					}
					state->wells[index].x = mouse_world_space_x * aspect_ratio;
					state->wells[index].y = mouse_world_space_y;
					state->wells[index].mass = 1;
					state->wells[index].radius = 0.1;
					state->wells[index].r = 0.3;
					state->wells[index].g = 0.3;
					state->wells[index].b = 0.3;
					state->wells[index].enabled = 1;
				}
			}
			break;
		case SDL_EVENT_MOUSE_BUTTON_UP:
			{
				state->holding = false;
			}
			break;
		case SDL_EVENT_MOUSE_WHEEL:
			{
				float mouse_x, mouse_y;
				SDL_GetMouseState(&mouse_x, &mouse_y);
				mouse_x += 0.25;
				mouse_y += 0.25;
				float mouse_world_space_x = (mouse_x / state->width * 2 - 1) * state->zoom + state->cam_x;
				float mouse_world_space_y = (((1-mouse_y / state->height) * 2 - 1) * state->zoom + state->cam_y);

				if(event->wheel.y > 0) {
				state->zoom /= 1 + fabs(event->wheel.y) / 3;
				state->cam_x += (mouse_world_space_x - state->cam_x) * (fabs(event->wheel.y)/3);
				state->cam_y += (mouse_world_space_y - state->cam_y) * (fabs(event->wheel.y)/3);
				} else {
				state->zoom *= 1 + fabs(event->wheel.y) / 3;
				state->cam_x -= (mouse_world_space_x - state->cam_x) * (fabs(event->wheel.y)/3);
				state->cam_y -= (mouse_world_space_y - state->cam_y) * (fabs(event->wheel.y)/3);
				}
			}
			break;
		case SDL_EVENT_MOUSE_MOTION:
			{
				float aspect_ratio = (float)state->width / state->height;
				float mouse_x, mouse_y;
				SDL_GetMouseState(&mouse_x, &mouse_y);
				if(state->holding) {
					if(state->well_hold_index == -1) {
						state->cam_x = state->hold_pos_x - (mouse_x / state->width * 2 - 1) * state->zoom;
						state->cam_y = state->hold_pos_y - ((1-mouse_y / state->height) * 2 - 1) * state->zoom;
					} else {
						state->wells[state->well_hold_index].x = (mouse_x / state->width * 2 - 1) * aspect_ratio * state->zoom - state->hold_pos_x + state->cam_x * aspect_ratio;
						state->wells[state->well_hold_index].y = ((1-mouse_y / state->height) * 2 - 1) * state->zoom - state->hold_pos_y + state->cam_y;
					}
				}
			}
			break;
		case SDL_EVENT_KEY_DOWN:
			switch(event->key.key) {
				case SDLK_M:
					state->mode = (state->mode + 1) % 2;
					break;
				case SDLK_C:
					switch(state->mode) {
						case 0:
						if(state->holding && state->well_hold_index != -1) {
							state->wells[state->well_hold_index].r = rand() / (double)RAND_MAX;
							state->wells[state->well_hold_index].g = rand() / (double)RAND_MAX;
							state->wells[state->well_hold_index].b = rand() / (double)RAND_MAX;
						}
						break;
						case 1:
							state->mandelbrot_r = rand() / (double)RAND_MAX * 10;
							state->mandelbrot_g = rand() / (double)RAND_MAX * 10;
							state->mandelbrot_b = rand() / (double)RAND_MAX * 10;
						break;
					}
					break;
				case SDLK_X:
					if(state->holding && state->well_hold_index != -1) {
						state->wells[state->well_hold_index].enabled = 0;
					}
					break;
				case SDLK_S:
					state->take_screenshot = 1;
					break;
			}
			break;
	}

	return SDL_APP_CONTINUE;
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

	glBindBuffer(GL_UNIFORM_BUFFER, state->well_buffer);
	glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(int), &state->well_count);
	glBufferSubData(GL_UNIFORM_BUFFER, 4 * sizeof(int), state->well_count*sizeof(well), state->wells);

	glUseProgram(state->program);

	glUniform2f(glGetUniformLocation(state->program, "uResolution"), state->width, state->height);
	
	glUniform1i(glGetUniformLocation(state->program, "uMode"), state->mode);
	glUniform2f(glGetUniformLocation(state->program, "uCamPosition"), state->cam_x, state->cam_y);
	glUniform1f(glGetUniformLocation(state->program, "uZoom"), state->zoom);

	glUniform3f(glGetUniformLocation(state->program, "uColor"), state->mandelbrot_r, state->mandelbrot_g, state->mandelbrot_b);

	glBindVertexArray(state->screen_tri_vao);
	glDrawArrays(GL_TRIANGLES, 0, 3);

	glUseProgram(state->well_program);
	glBindVertexArray(state->quad_vao);
	glUniform2f(glGetUniformLocation(state->well_program, "uResolution"), state->width, state->height);
	glUniform2f(glGetUniformLocation(state->well_program, "uCamPos"), state->cam_x/state->zoom, state->cam_y/state->zoom);

	if(!state->take_screenshot) {
		for(int i = 0; i < state->well_count; ++i) {
			if(!state->wells[i].enabled) continue;
			glUniform2f(glGetUniformLocation(state->well_program, "uPos"), state->wells[i].x/state->zoom, state->wells[i].y/state->zoom);
			glUniform2f(glGetUniformLocation(state->well_program, "uScale"), 0.06, 0.06);
			glUniform4f(glGetUniformLocation(state->well_program, "uColor"), 1, 1, 1, 1);
			glDrawArrays(GL_TRIANGLES, 0, 6);

			glUniform2f(glGetUniformLocation(state->well_program, "uScale"), 0.04, 0.04);
			glUniform4f(glGetUniformLocation(state->well_program, "uColor"), state->wells[i].r, state->wells[i].g, state->wells[i].b, 1);
			glDrawArrays(GL_TRIANGLES, 0, 6);
		}
	}

	if(state->take_screenshot) {
		GLubyte *pixels = malloc(sizeof(GLubyte) * state->width * state->height * 4);
		glReadPixels(0,0,state->width, state->height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
		FILE *image = fopen("image.bmp", "wb");
		//fprintf(ppm, "P6\n%i %i\n255\n", state->width, state->height);
		/*int x = 0;
		for(int i = 0; i < state->width * state->height; ++i) {
			int x = i % state->width;
			int y = i / state->width;
			fprintf(ppm, "%c", pixels[((state->height - y - 1) * state->width + x) * 3 + 0]);
			fprintf(ppm, "%c", pixels[((state->height - y - 1) * state->width + x) * 3 + 1]);
			fprintf(ppm, "%c", pixels[((state->height - y - 1) * state->width + x) * 3 + 2]);
		}*/
		int file_size = 100 + state->width * state->height * 3;

		int rvalue_temp = 0;
		uint16_t rvalue_temp_16 = 0;

		fwrite("BM", 2, 1, image);
		fwrite(&file_size, 4, 1, image);
		fwrite(&rvalue_temp, 4, 1, image);

		rvalue_temp = 100;
		fwrite(&rvalue_temp, 4, 1, image);

		rvalue_temp = 40;
		fwrite(&rvalue_temp, 4, 1, image); // header size
		fwrite(&state->width, 4, 1, image); // width
		fwrite(&state->height, 4, 1, image); // height

		rvalue_temp_16 = 1;
		fwrite(&rvalue_temp_16, 2, 1, image); // planes (?) 1 as 16 bit
		rvalue_temp_16 = 24;
		fwrite(&rvalue_temp_16, 2, 1, image); // bpp

		rvalue_temp = 0;
		fwrite(&rvalue_temp, 4, 1, image); // type of compression
		fwrite(&rvalue_temp, 4, 1, image); // imagesize (can be 0 if no compression)

		fwrite(&rvalue_temp, 4, 1, image); // meter stuff (0 unspecified)
		fwrite(&rvalue_temp, 4, 1, image); // meter stuff (0 unspecified)

		fwrite(&rvalue_temp, 4, 1, image); // color table stuff
		fwrite(&rvalue_temp, 4, 1, image);


		fseek(image, 100, SEEK_SET);

		for(int i = 0; i < state->width * state->height; ++i) {
			// bmp is bottom up like the pixel data so you dont need any shenanigans
			// but its bgr instead of rgb so reverse order 
			fprintf(image, "%c", pixels[i * 4 + 2]);
			fprintf(image, "%c", pixels[i * 4 + 1]);
			fprintf(image, "%c", pixels[i * 4 + 0]);
		}



		fclose(image);
		free(pixels);
	}


	state->take_screenshot = false;
	SDL_GL_SwapWindow(state->window);
	return SDL_APP_CONTINUE;
}
