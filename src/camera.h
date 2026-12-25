#ifndef SISKIN_CAMERA_H
#define SISKIN_CAMERA_H

typedef struct {
    double x, y; // World coordinates of the lower-left corner, in um.
    double zoom; // Framebuffer pixels per um.
} camera_t;

// Screen coordinates are in framebuffer pixels, with Y pointing up.
void camera_pan(camera_t *camera, double dx, double dy);
void camera_zoom_at(camera_t *camera, double x, double y, double steps);
void camera_screen_to_world(const camera_t *camera, double x, double y,
                            double *world_x, double *world_y);

#endif
