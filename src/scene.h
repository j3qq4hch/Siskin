#ifndef SISKIN_SCENE_H
#define SISKIN_SCENE_H

#include <stdbool.h>
#include "geometry.h"

typedef struct {
    line_t *items;
    int count;
    bool dirty;
} line_array_t;

typedef struct {
    arc_t *items;
    int count;
    bool dirty;
} arc_array_t;

typedef struct {
    shape_t *items;
    int count;
    bool dirty;
} shape_array_t;

typedef struct {
    via_t *items;
    int count;
    bool dirty;
} via_array_t;

typedef struct {
    float r, g, b, a; // Normalized components, 0..1.
} rgba_t;

typedef struct {
    rgba_t background_color;
} scene_settings_t;

typedef struct {
    scene_settings_t settings;
    line_array_t lines;
    line_array_t fill_lines;
    arc_array_t arcs;
    shape_array_t shapes;
    via_array_t vias;
} scene_t;

void scene_init(scene_t *scene);

// CPU-owned editable geometry. Setters copy the input and invalidate the batch.
// Direct edits to an array must also set its dirty flag.
bool scene_set_lines(scene_t *scene, const line_t *items, int count);
bool scene_set_fill_lines(scene_t *scene, const line_t *items, int count);
bool scene_set_arcs(scene_t *scene, const arc_t *items, int count);
bool scene_set_shapes(scene_t *scene, const shape_t *items, int count);
bool scene_set_vias(scene_t *scene, const via_t *items, int count);
void scene_destroy(scene_t *scene);

#endif
