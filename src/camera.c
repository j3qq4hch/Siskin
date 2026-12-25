#include <math.h>
#include "camera.h"

static void move_origin(camera_t *camera, double dx, double dy) {
    // Keep integer origin subtraction within int32_t even far outside the document.
    const double limit = 1000000000.0;
    camera->x = fmax(-limit, fmin(limit, camera->x + dx));
    camera->y = fmax(-limit, fmin(limit, camera->y + dy));
}

void camera_pan(camera_t *camera, double dx, double dy) {
    move_origin(camera, -dx / camera->zoom, -dy / camera->zoom);
}

void camera_zoom_at(camera_t *camera, double x, double y, double steps) {
    const double old_zoom = camera->zoom;
    const double new_zoom = fmax(0.00001, fmin(100.0, old_zoom * pow(1.2, steps)));
    // Preserve the world point beneath the mouse across the zoom.
    const double change = 1.0 / old_zoom - 1.0 / new_zoom;
    move_origin(camera, x * change, y * change);
    camera->zoom = new_zoom;
}

void camera_screen_to_world(const camera_t *camera, double x, double y,
                            double *world_x, double *world_y) {
    *world_x = camera->x + x / camera->zoom;
    *world_y = camera->y + y / camera->zoom;
}
