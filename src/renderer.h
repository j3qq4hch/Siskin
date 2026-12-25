#ifndef SISKIN_RENDERER_H
#define SISKIN_RENDERER_H

#include <stdbool.h>
#include "scene.h"
#include "camera.h"

bool renderer_init(void);
bool renderer_frame(scene_t *scene, const camera_t *camera, int width, int height,
                    double cursor_x_mm, double cursor_y_mm, double fps);
void renderer_shutdown(void);

#endif
