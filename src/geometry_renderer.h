#ifndef SISKIN_GEOMETRY_RENDERER_H
#define SISKIN_GEOMETRY_RENDERER_H

#include <stdbool.h>
#include "geometry.h"
#include "camera.h"

bool geometry_renderer_init(void);

// Replace a batch's GPU buffer with a copy of the supplied geometry.
// Passing NULL and zero clears the batch.
bool geometry_renderer_set_lines(const line_t *lines, int count);
bool geometry_renderer_set_fill_lines(const line_t *lines, int count);
bool geometry_renderer_set_arcs(const arc_t *arcs, int count);
bool geometry_renderer_set_shapes(const shape_t *shapes, int count);
bool geometry_renderer_set_vias(const via_t *vias, int count);
void geometry_renderer_draw(float viewport_width, float viewport_height, const camera_t *camera,
                            const float background_rgb[3]);

#endif
