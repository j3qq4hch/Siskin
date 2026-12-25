#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "window.h"
#include "renderer.h"
#include "test_data.h"

#define LOG_IMPLEMENTATION
#include "log.h"

int main(int argc, char *argv[]) {
    bool benchmark_mode = false;
    int object_count = 10000;
    if (argc > 1) {
        if (strcmp(argv[1], "--benchmark") != 0 || argc > 3) {
            LOG_INFO("Usage: siskin.exe [--benchmark [object_count]]");
            return 1;
        }
        benchmark_mode = true;
        if (argc == 3) {
            char *end;
            errno = 0;
            const long count = strtol(argv[2], &end, 10);
            if (errno == ERANGE || end == argv[2] || *end != '\0' || count <= 0 || count > INT_MAX) {
                LOG_INFO("Invalid benchmark object count: %s", argv[2]);
                return 1;
            }
            object_count = (int)count;
        }
    }

    window_t window;
    if (!window_init(&window, benchmark_mode ? "Siskin Benchmark" : "Siskin 2D Prototype",
                     800, 600, !benchmark_mode)) return 1;

    scene_t scene;
    scene_init(&scene);
    benchmark_t benchmark = {0};
    int result = 1;

    const bool loaded = benchmark_mode ? benchmark_load(&scene, object_count, &benchmark) :
                                         test_data_load(&scene);
    if (!loaded) {
        LOG_INFO("Failed to load %s geometry", benchmark_mode ? "benchmark" : "test");
    } else if (renderer_init()) {
        result = benchmark_mode ? window_run_benchmark(&window, &scene, &benchmark) :
                                  window_run(&window, &scene);
    }

    renderer_shutdown();
    scene_destroy(&scene);
    window_destroy(&window);
    return result;
}
