#ifndef SISKIN_BENCHMARK_H
#define SISKIN_BENCHMARK_H

#include "scene.h"

typedef struct {
    int object_count;
    int32_t width_um, height_um;
} benchmark_t;

bool benchmark_load(scene_t *scene, int object_count, benchmark_t *benchmark);

#endif
