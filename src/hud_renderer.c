#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <SDL3/SDL.h>
#include "hud_renderer.h"
#include "sokol_gfx.h"
#include "shaders.h"

#define STB_RECT_PACK_IMPLEMENTATION
#include "stb_rect_pack.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

typedef struct {
    float x0, y0, x1, y1;
    float u0, v0, u1, v1;
    uint8_t color[4];
} hud_instance;

enum {
    ATLAS_WIDTH = 256,
    ATLAS_HEIGHT = 256,
    FIRST_GLYPH = 32,
    GLYPH_COUNT = 95,
    COORD_TEXT_CAPACITY = 96,
    FPS_TEXT_CAPACITY = 32,
    MAX_HUD_INSTANCES = COORD_TEXT_CAPACITY + FPS_TEXT_CAPACITY,
};
static const float font_height = 20.0f;
static stbtt_packedchar glyphs[GLYPH_COUNT];
static float font_ascent;
static float font_line_height;
static hud_instance instances[MAX_HUD_INSTANCES];
static int instance_count;
static sg_pipeline pipeline;
static sg_bindings bindings;

static bool init_font_atlas(void) {
    const char *base_path = SDL_GetBasePath();
    char *font_path = NULL;
    if (!base_path || SDL_asprintf(&font_path, "%sassets/fonts/DejaVuSansMono.ttf", base_path) < 0) {
        return false;
    }
    size_t font_size;
    unsigned char *font_data = SDL_LoadFile(font_path, &font_size);
    if (!font_data) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to load %s: %s", font_path, SDL_GetError());
    }
    SDL_free(font_path);
    if (!font_data) return false;

    stbtt_fontinfo font;
    const int font_offset = font_size >= 12 ? stbtt_GetFontOffsetForIndex(font_data, 0) : -1;
    if (font_offset < 0 || !stbtt_InitFont(&font, font_data, font_offset)) {
        SDL_free(font_data);
        return false;
    }
    int ascent, descent, line_gap;
    stbtt_GetFontVMetrics(&font, &ascent, &descent, &line_gap);
    const float scale = stbtt_ScaleForPixelHeight(&font, font_height);
    font_ascent = ceilf(ascent * scale);
    font_line_height = ceilf((ascent - descent + line_gap) * scale);

    unsigned char pixels[ATLAS_WIDTH * ATLAS_HEIGHT] = {0};
    stbtt_pack_context pack;
    // Keep the last row free for a solid white texel used by the label backgrounds.
    if (!stbtt_PackBegin(&pack, pixels, ATLAS_WIDTH, ATLAS_HEIGHT - 1, ATLAS_WIDTH, 1, NULL)) {
        SDL_free(font_data);
        return false;
    }
    const int packed = stbtt_PackFontRange(&pack, font_data, 0, font_height,
                                          FIRST_GLYPH, GLYPH_COUNT, glyphs);
    stbtt_PackEnd(&pack);
    SDL_free(font_data);
    if (!packed) return false;

    pixels[(ATLAS_HEIGHT - 1) * ATLAS_WIDTH] = 255;
    const sg_image atlas = sg_make_image(&(sg_image_desc){
        .width = ATLAS_WIDTH,
        .height = ATLAS_HEIGHT,
        .pixel_format = SG_PIXELFORMAT_R8,
        .data = SG_RANGE(pixels),
        .label = "HUD glyph atlas",
    });
    if (sg_query_image_state(atlas) != SG_RESOURCESTATE_VALID) return false;
    bindings.views[0] = sg_make_view(&(sg_view_desc){ .texture.image = atlas });
    bindings.samplers[0] = sg_make_sampler(&(sg_sampler_desc){
        .min_filter = SG_FILTER_LINEAR,
        .mag_filter = SG_FILTER_LINEAR,
        .wrap_u = SG_WRAP_CLAMP_TO_EDGE,
        .wrap_v = SG_WRAP_CLAMP_TO_EDGE,
    });
    return sg_query_view_state(bindings.views[0]) == SG_RESOURCESTATE_VALID &&
           sg_query_sampler_state(bindings.samplers[0]) == SG_RESOURCESTATE_VALID;
}

bool hud_renderer_init(void) {
    if (!init_font_atlas()) return false;
    const sg_shader shader = sg_make_shader(&(sg_shader_desc){
        .vertex_func.source = hud_vertex_source,
        .fragment_func.source = hud_fragment_source,
        .uniform_blocks[0] = {
            .stage = SG_SHADERSTAGE_VERTEX,
            .size = 2 * sizeof(float),
            .glsl_uniforms[0] = { .type = SG_UNIFORMTYPE_FLOAT2, .glsl_name = "viewport" },
        },
        .views[0].texture = {
            .stage = SG_SHADERSTAGE_FRAGMENT,
            .image_type = SG_IMAGETYPE_2D,
            .sample_type = SG_IMAGESAMPLETYPE_FLOAT,
        },
        .samplers[0] = {
            .stage = SG_SHADERSTAGE_FRAGMENT,
            .sampler_type = SG_SAMPLERTYPE_FILTERING,
        },
        .texture_sampler_pairs[0] = {
            .stage = SG_SHADERSTAGE_FRAGMENT,
            .view_slot = 0,
            .sampler_slot = 0,
            .glsl_name = "font_atlas",
        },
        .label = "HUD text shader",
    });
    if (sg_query_shader_state(shader) != SG_RESOURCESTATE_VALID) return false;

    pipeline = sg_make_pipeline(&(sg_pipeline_desc){
        .shader = shader,
        .primitive_type = SG_PRIMITIVETYPE_TRIANGLES,
        .layout.attrs = {
            { .format = SG_VERTEXFORMAT_FLOAT4, .offset = offsetof(hud_instance, x0) },
            { .format = SG_VERTEXFORMAT_FLOAT4, .offset = offsetof(hud_instance, u0) },
            { .format = SG_VERTEXFORMAT_UBYTE4N, .offset = offsetof(hud_instance, color) },
        },
        .layout.buffers[0] = { .stride = sizeof(hud_instance), .step_func = SG_VERTEXSTEP_PER_INSTANCE },
        .colors[0].blend = {
            .enabled = true,
            .src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA,
            .dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            .src_factor_alpha = SG_BLENDFACTOR_ONE,
            .dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
        },
    });
    if (sg_query_pipeline_state(pipeline) != SG_RESOURCESTATE_VALID) return false;

    bindings.vertex_buffers[0] = sg_make_buffer(&(sg_buffer_desc){
        .size = sizeof instances,
        .usage = { .vertex_buffer = true, .write_transient = true },
        .label = "HUD glyph instances",
    });
    return sg_query_buffer_state(bindings.vertex_buffers[0]) == SG_RESOURCESTATE_VALID;
}

static int glyph_index(unsigned char ch) {
    if (ch < FIRST_GLYPH || ch >= FIRST_GLYPH + GLYPH_COUNT) ch = '?';
    return ch - FIRST_GLYPH;
}

static void add_label(const char *text, int width, int height, bool top_right) {
    const float margin = 8.0f;
    const float padding = 6.0f;
    float text_width = 0.0f;
    for (const char *ch = text; *ch; ++ch) {
        text_width += glyphs[glyph_index((unsigned char)*ch)].xadvance;
    }
    const float box_width = ceilf(text_width) + 2.0f * padding;
    const float box_height = font_line_height + 2.0f * padding;
    const float x = top_right ? (float)width - margin - box_width : margin;
    const float y = top_right ? margin : (float)height - margin - box_height;
    const float white_u = 0.5f / ATLAS_WIDTH;
    const float white_v = (ATLAS_HEIGHT - 0.5f) / ATLAS_HEIGHT;
    instances[instance_count++] = (hud_instance){
        .x0 = x, .y0 = y, .x1 = x + box_width, .y1 = y + box_height,
        .u0 = white_u, .v0 = white_v, .u1 = white_u, .v1 = white_v,
        .color = { 11, 16, 23, 235 },
    };

    float pen_x = x + padding;
    float pen_y = y + padding + font_ascent;
    for (const char *ch = text; *ch; ++ch) {
        stbtt_aligned_quad q;
        stbtt_GetPackedQuad(glyphs, ATLAS_WIDTH, ATLAS_HEIGHT, glyph_index((unsigned char)*ch),
                            &pen_x, &pen_y, &q, 1);
        if (q.x0 == q.x1 || q.y0 == q.y1) continue;
        instances[instance_count++] = (hud_instance){
            .x0 = q.x0, .y0 = q.y0, .x1 = q.x1, .y1 = q.y1,
            .u0 = q.s0, .v0 = q.t0, .u1 = q.s1, .v1 = q.t1,
            .color = { 230, 238, 245, 255 },
        };
    }
}

void hud_renderer_prepare(int width, int height, double x_mm, double y_mm, double fps) {
    char coordinates[COORD_TEXT_CAPACITY];
    char frame_rate[FPS_TEXT_CAPACITY];
    snprintf(coordinates, sizeof coordinates, "X: %.3f mm  Y: %.3f mm", x_mm, y_mm);
    snprintf(frame_rate, sizeof frame_rate, "FPS: %.1f", fps);

    instance_count = 0;
    add_label(coordinates, width, height, false);
    add_label(frame_rate, width, height, true);
    sg_write_buffer_transient(&(sg_write_buffer_desc){
        .src.data = { .ptr = instances, .size = (size_t)instance_count * sizeof instances[0] },
        .dst.buffer = bindings.vertex_buffers[0],
    });
}

void hud_renderer_draw(int width, int height) {
    const float viewport[2] = { (float)width, (float)height };
    sg_apply_pipeline(pipeline);
    sg_apply_bindings(&bindings);
    sg_apply_uniforms(0, &SG_RANGE(viewport));
    sg_draw(0, 6, instance_count);
}
