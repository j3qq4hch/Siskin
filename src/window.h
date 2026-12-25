#ifndef SISKIN_WINDOW_H
#define SISKIN_WINDOW_H

#include <stdbool.h>
#include <SDL3/SDL_video.h>
#include "scene.h"
#include "benchmark.h"

typedef struct {
    SDL_Window *handle;
    SDL_GLContext context;
} window_t;

bool window_init(window_t *window, const char *title, int width, int height, bool vsync);
int window_run(window_t *window, scene_t *scene);
int window_run_benchmark(window_t *window, scene_t *scene, const benchmark_t *benchmark);
void window_destroy(window_t *window);

#endif
