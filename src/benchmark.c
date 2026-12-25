#include <math.h>
#include <stdlib.h>
#include "benchmark.h"

bool benchmark_load(scene_t *scene, int object_count, benchmark_t *benchmark) {
    if (object_count <= 0) return false;

    enum { CELL_SIZE = 1000, TYPE_COUNT = 5, MAX_SPAN = 20000000 };
    const int columns = (int)ceil(sqrt((double)object_count));
    const int rows = object_count / columns + (object_count % columns != 0);
    if (columns > MAX_SPAN / CELL_SIZE || rows > MAX_SPAN / CELL_SIZE) return false;

    const int32_t width = columns * CELL_SIZE;
    const int32_t height = rows * CELL_SIZE;
    int counts[TYPE_COUNT];
    for (int type = 0; type < TYPE_COUNT; ++type) {
        counts[type] = object_count / TYPE_COUNT + (type < object_count % TYPE_COUNT);
    }

    scene_t loaded = {
        .settings = scene->settings,
        .lines = { .count = counts[0], .dirty = true },
        .fill_lines = { .count = counts[1], .dirty = true },
        .arcs = { .count = counts[2], .dirty = true },
        .shapes = { .count = counts[3], .dirty = true },
        .vias = { .count = counts[4], .dirty = true },
    };
    loaded.lines.items = calloc((size_t)counts[0], sizeof(line_t));
    loaded.fill_lines.items = calloc((size_t)counts[1], sizeof(line_t));
    loaded.arcs.items = calloc((size_t)counts[2], sizeof(arc_t));
    loaded.shapes.items = calloc((size_t)counts[3], sizeof(shape_t));
    loaded.vias.items = calloc((size_t)counts[4], sizeof(via_t));
    if ((counts[0] && !loaded.lines.items) || (counts[1] && !loaded.fill_lines.items) ||
        (counts[2] && !loaded.arcs.items) || (counts[3] && !loaded.shapes.items) ||
        (counts[4] && !loaded.vias.items)) {
        scene_destroy(&loaded);
        return false;
    }

    for (int i = 0; i < object_count; ++i) {
        const int32_t x = -width / 2 + (i % columns) * CELL_SIZE + CELL_SIZE / 2;
        const int32_t y = -height / 2 + (i / columns) * CELL_SIZE + CELL_SIZE / 2;
        const int index = i / TYPE_COUNT;
        switch (i % TYPE_COUNT) {
            case 0:
                loaded.lines.items[index] = (line_t){
                    .start = {x - 350, y - 150}, .end = {x + 350, y + 150}, .width = 160,
                };
                break;
            case 1:
                loaded.fill_lines.items[index] = (line_t){
                    .start = {x - 400, y}, .end = {x + 400, y}, .width = 100,
                };
                break;
            case 2:
                loaded.arcs.items[index] = (arc_t){
                    .start = {x - 300, y}, .end = {x + 300, y},
                    .curve = index % 2 == 0 ? 90000 : -180000, .width = 120,
                };
                break;
            case 3:
                loaded.shapes.items[index] = (shape_t){
                    .center = {x, y}, .width = 650, .height = 400,
                    .rot = (index % 8) * 45000, .roundness = (uint32_t)(index % 3) * 50,
                };
                break;
            case 4:
                loaded.vias.items[index] = (via_t){
                    .center = {x, y}, .diameter = 500, .drill = 220,
                };
                break;
        }
    }

    scene_destroy(scene);
    *scene = loaded;
    *benchmark = (benchmark_t){ .object_count = object_count, .width_um = width, .height_um = height };
    return true;
}
