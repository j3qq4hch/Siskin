#ifndef SISKIN_HUD_RENDERER_H
#define SISKIN_HUD_RENDERER_H

#include <stdbool.h>

bool hud_renderer_init(void);
void hud_renderer_prepare(int width, int height, double x_mm, double y_mm, double fps);
void hud_renderer_draw(int width, int height);

#endif
