#include <stdlib.h>
#include <string.h>
#include "scene.h"

void scene_init(scene_t *scene) {
    *scene = (scene_t){
        .settings.background_color = { 0.05f, 0.07f, 0.10f, 1.0f },
    };
}

static bool copy_items(const void *items, int count, size_t item_size, void **copy) {
    if (count < 0 || (count > 0 && !items) || (size_t)count > SIZE_MAX / item_size) {
        return false;
    }
    *copy = NULL;
    if (count > 0) {
        const size_t size = (size_t)count * item_size;
        *copy = malloc(size);
        if (!*copy) return false;
        memcpy(*copy, items, size);
    }
    return true;
}

bool scene_set_lines(scene_t *scene, const line_t *items, int count) {
    void *copy;
    if (!copy_items(items, count, sizeof *items, &copy)) return false;
    free(scene->lines.items);
    scene->lines = (line_array_t){ .items = copy, .count = count, .dirty = true };
    return true;
}

bool scene_set_fill_lines(scene_t *scene, const line_t *items, int count) {
    void *copy;
    if (!copy_items(items, count, sizeof *items, &copy)) return false;
    free(scene->fill_lines.items);
    scene->fill_lines = (line_array_t){ .items = copy, .count = count, .dirty = true };
    return true;
}

bool scene_set_arcs(scene_t *scene, const arc_t *items, int count) {
    void *copy;
    if (!copy_items(items, count, sizeof *items, &copy)) return false;
    free(scene->arcs.items);
    scene->arcs = (arc_array_t){ .items = copy, .count = count, .dirty = true };
    return true;
}

bool scene_set_shapes(scene_t *scene, const shape_t *items, int count) {
    void *copy;
    if (!copy_items(items, count, sizeof *items, &copy)) return false;
    free(scene->shapes.items);
    scene->shapes = (shape_array_t){ .items = copy, .count = count, .dirty = true };
    return true;
}

bool scene_set_vias(scene_t *scene, const via_t *items, int count) {
    void *copy;
    if (!copy_items(items, count, sizeof *items, &copy)) return false;
    free(scene->vias.items);
    scene->vias = (via_array_t){ .items = copy, .count = count, .dirty = true };
    return true;
}

void scene_destroy(scene_t *scene) {
    free(scene->lines.items);
    free(scene->fill_lines.items);
    free(scene->arcs.items);
    free(scene->shapes.items);
    free(scene->vias.items);
    *scene = (scene_t){0};
}
