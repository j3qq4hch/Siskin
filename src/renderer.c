#include "renderer.h"
#include "log.h"

#define SOKOL_GFX_IMPL
#define SOKOL_GLCORE
#include "sokol_gfx.h"
#include "sokol_log.h"
#include "geometry_renderer.h"
#include "hud_renderer.h"

#define SHADERS_IMPLEMENTATION
#include "shaders.h"

static const scene_t *uploaded_scene;

bool renderer_init(void) {
    uploaded_scene = NULL;
    sg_setup(&(sg_desc){
        .environment.defaults = {
            .color_format = SG_PIXELFORMAT_RGBA8,
            .depth_format = SG_PIXELFORMAT_DEPTH,
            .sample_count = 1,
        },
        .logger.func = slog_func,
    });

    if (!geometry_renderer_init()) {
        LOG_INFO("Failed to initialize geometry renderer");
        return false;
    }
    if (!hud_renderer_init()) {
        LOG_INFO("Failed to initialize HUD renderer");
        return false;
    }
    return true;
}

static bool sync_geometry(scene_t *scene) {
    const bool new_scene = uploaded_scene != scene;
    if (new_scene || scene->fill_lines.dirty) {
        if (!geometry_renderer_set_fill_lines(scene->fill_lines.items, scene->fill_lines.count)) {
            LOG_INFO("Failed to upload fill lines");
            return false;
        }
        scene->fill_lines.dirty = false;
    }
    if (new_scene || scene->lines.dirty) {
        if (!geometry_renderer_set_lines(scene->lines.items, scene->lines.count)) {
            LOG_INFO("Failed to upload lines");
            return false;
        }
        scene->lines.dirty = false;
    }
    if (new_scene || scene->arcs.dirty) {
        if (!geometry_renderer_set_arcs(scene->arcs.items, scene->arcs.count)) {
            LOG_INFO("Failed to upload arcs");
            return false;
        }
        scene->arcs.dirty = false;
    }
    if (new_scene || scene->shapes.dirty) {
        if (!geometry_renderer_set_shapes(scene->shapes.items, scene->shapes.count)) {
            LOG_INFO("Failed to upload shapes");
            return false;
        }
        scene->shapes.dirty = false;
    }
    if (new_scene || scene->vias.dirty) {
        if (!geometry_renderer_set_vias(scene->vias.items, scene->vias.count)) {
            LOG_INFO("Failed to upload vias");
            return false;
        }
        scene->vias.dirty = false;
    }
    uploaded_scene = scene;
    return true;
}

bool renderer_frame(scene_t *scene, const camera_t *camera, int width, int height,
                    double cursor_x_mm, double cursor_y_mm, double fps) {
    if (!sync_geometry(scene)) return false;
    hud_renderer_prepare(width, height, cursor_x_mm, cursor_y_mm, fps);

    const rgba_t background = scene->settings.background_color;
    sg_begin_pass(&(sg_pass){
        .swapchain = { .width = width, .height = height, .gl.framebuffer = 0 },
        .action.colors[0] = {
            .load_action = SG_LOADACTION_CLEAR,
            .clear_value = { background.r, background.g, background.b, background.a },
        },
    });
    const float background_rgb[3] = { background.r, background.g, background.b };
    geometry_renderer_draw((float)width, (float)height, camera, background_rgb);
    hud_renderer_draw(width, height);
    sg_end_pass();
    sg_commit();
    return true;
}

void renderer_shutdown(void) {
    if (sg_isvalid()) sg_shutdown();
    uploaded_scene = NULL;
}
