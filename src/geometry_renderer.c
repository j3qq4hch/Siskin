#include <stddef.h>
#include "geometry_renderer.h"
#include "sokol_gfx.h"
#include "shaders.h"

typedef struct {
    sg_pipeline pipeline;
    sg_bindings bindings;
    int count;
} primitive_batch;

static primitive_batch lines, fill_lines, arcs, shapes, vias;

typedef struct {
    float viewport[2];
    int32_t origin[2];
    float fraction[2];
    float zoom;
    float padding;
} camera_uniforms;

typedef struct {
    float color[4];
    int32_t hole_pass;
    float padding[3]; // std140 alignment.
} via_pass_uniforms;

static bool init_batch(primitive_batch *batch, sg_shader_desc *shader_desc,
                       sg_vertex_layout_state layout) {
    shader_desc->uniform_blocks[0] = (sg_shader_uniform_block){
        .stage = SG_SHADERSTAGE_VERTEX,
        .size = sizeof(camera_uniforms),
        .layout = SG_UNIFORMLAYOUT_STD140,
        .glsl_uniforms = {
            { .type = SG_UNIFORMTYPE_FLOAT2, .glsl_name = "viewport" },
            { .type = SG_UNIFORMTYPE_INT2, .glsl_name = "camera_origin" },
            { .type = SG_UNIFORMTYPE_FLOAT2, .glsl_name = "camera_fraction" },
            { .type = SG_UNIFORMTYPE_FLOAT, .glsl_name = "camera_zoom" },
        },
    };
    const sg_shader shader = sg_make_shader(shader_desc);
    if (sg_query_shader_state(shader) != SG_RESOURCESTATE_VALID) {
        return false;
    }

    batch->pipeline = sg_make_pipeline(&(sg_pipeline_desc){
        .shader = shader,
        .primitive_type = SG_PRIMITIVETYPE_TRIANGLES,
        .layout = layout,
        .colors[0].blend = {
            .enabled = true,
            .src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA,
            .dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
            .src_factor_alpha = SG_BLENDFACTOR_ONE,
            .dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
        },
    });
    return sg_query_pipeline_state(batch->pipeline) == SG_RESOURCESTATE_VALID;
}

static bool init_line_batch(primitive_batch *batch, const char *fragment_source, const char *label) {
    return init_batch(batch, &(sg_shader_desc){
        .vertex_func.source = line_vertex_source,
        .fragment_func.source = fragment_source,
        .attrs = {
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
        },
        .label = label,
    }, (sg_vertex_layout_state){
        .buffers[0] = { .stride = sizeof(line_t), .step_func = SG_VERTEXSTEP_PER_INSTANCE },
        .attrs = {
            { .format = SG_VERTEXFORMAT_INT2, .offset = offsetof(line_t, start) },
            { .format = SG_VERTEXFORMAT_INT2, .offset = offsetof(line_t, end) },
            { .format = SG_VERTEXFORMAT_INT, .offset = offsetof(line_t, width) },
        },
    });
}

bool geometry_renderer_init(void) {
    lines = (primitive_batch){0};
    fill_lines = (primitive_batch){0};
    arcs = (primitive_batch){0};
    shapes = (primitive_batch){0};
    vias = (primitive_batch){0};
    return init_line_batch(&lines, line_fragment_source, "line shader") &&
        init_line_batch(&fill_lines, fill_line_fragment_source, "fill line shader") &&
        init_batch(&arcs, &(sg_shader_desc){
        .vertex_func.source = arc_vertex_source,
        .fragment_func.source = arc_fragment_source,
        .attrs = {
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
        },
        .label = "arc shader",
    }, (sg_vertex_layout_state){
        .buffers[0] = { .stride = sizeof(arc_t), .step_func = SG_VERTEXSTEP_PER_INSTANCE },
        .attrs = {
            { .format = SG_VERTEXFORMAT_INT2, .offset = offsetof(arc_t, start) },
            { .format = SG_VERTEXFORMAT_INT2, .offset = offsetof(arc_t, end) },
            { .format = SG_VERTEXFORMAT_INT, .offset = offsetof(arc_t, curve) },
            { .format = SG_VERTEXFORMAT_INT, .offset = offsetof(arc_t, width) },
        },
    }) && init_batch(&shapes, &(sg_shader_desc){
        .vertex_func.source = shape_vertex_source,
        .fragment_func.source = shape_fragment_source,
        .attrs = {
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_UINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
        },
        .label = "shape shader",
    }, (sg_vertex_layout_state){
        .buffers[0] = { .stride = sizeof(shape_t), .step_func = SG_VERTEXSTEP_PER_INSTANCE },
        .attrs = {
            { .format = SG_VERTEXFORMAT_INT2, .offset = offsetof(shape_t, center) },
            { .format = SG_VERTEXFORMAT_INT2, .offset = offsetof(shape_t, width) },
            { .format = SG_VERTEXFORMAT_INT, .offset = offsetof(shape_t, rot) },
            { .format = SG_VERTEXFORMAT_UINT, .offset = offsetof(shape_t, roundness) },
            { .format = SG_VERTEXFORMAT_INT, .offset = offsetof(shape_t, outline) },
        },
    }) && init_batch(&vias, &(sg_shader_desc){
        .vertex_func.source = via_vertex_source,
        .fragment_func.source = via_fragment_source,
        .attrs = {
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
            { .base_type = SG_SHADERATTRBASETYPE_SINT },
        },
        .uniform_blocks[1] = {
            .stage = SG_SHADERSTAGE_VERTEX,
            .size = sizeof(via_pass_uniforms),
            .layout = SG_UNIFORMLAYOUT_STD140,
            .glsl_uniforms = {
                { .type = SG_UNIFORMTYPE_FLOAT4, .glsl_name = "pass_color" },
                { .type = SG_UNIFORMTYPE_INT, .glsl_name = "hole_pass" },
            },
        },
        .label = "via shader",
    }, (sg_vertex_layout_state){
        .buffers[0] = { .stride = sizeof(via_t), .step_func = SG_VERTEXSTEP_PER_INSTANCE },
        .attrs = {
            { .format = SG_VERTEXFORMAT_INT2, .offset = offsetof(via_t, center) },
            { .format = SG_VERTEXFORMAT_INT, .offset = offsetof(via_t, diameter) },
            { .format = SG_VERTEXFORMAT_INT, .offset = offsetof(via_t, drill) },
        },
    });
}

static bool set_batch(primitive_batch *batch, const void *data, int count, size_t item_size) {
    sg_buffer buffer = {0};
    if (count < 0 || (count > 0 && !data)) {
        return false;
    }
    if (count > 0) {
        buffer = sg_make_buffer(&(sg_buffer_desc){
            .data = { .ptr = data, .size = (size_t)count * item_size },
        });
        if (sg_query_buffer_state(buffer) != SG_RESOURCESTATE_VALID) {
            sg_destroy_buffer(buffer);
            return false;
        }
    }

    sg_destroy_buffer(batch->bindings.vertex_buffers[0]);
    batch->bindings.vertex_buffers[0] = buffer;
    batch->count = count;
    return true;
}

bool geometry_renderer_set_lines(const line_t *data, int count) {
    return set_batch(&lines, data, count, sizeof *data);
}

bool geometry_renderer_set_fill_lines(const line_t *data, int count) {
    return set_batch(&fill_lines, data, count, sizeof *data);
}

bool geometry_renderer_set_arcs(const arc_t *data, int count) {
    return set_batch(&arcs, data, count, sizeof *data);
}

bool geometry_renderer_set_shapes(const shape_t *data, int count) {
    return set_batch(&shapes, data, count, sizeof *data);
}

bool geometry_renderer_set_vias(const via_t *data, int count) {
    return set_batch(&vias, data, count, sizeof *data);
}

static void draw_batch(const primitive_batch *batch, const sg_range *uniforms) {
    if (batch->count == 0) {
        return;
    }
    sg_apply_pipeline(batch->pipeline);
    sg_apply_bindings(&batch->bindings);
    sg_apply_uniforms(0, uniforms);
    sg_draw(0, 6, batch->count);
}

static void draw_vias(const sg_range *camera, const float background_rgb[3]) {
    if (vias.count == 0) return;

    const via_pass_uniforms copper = {
        .color = { 0.20f, 0.85f, 1.0f, 1.0f },
    };
    const via_pass_uniforms holes = {
        .color = { background_rgb[0], background_rgb[1], background_rgb[2], 1.0f },
        .hole_pass = 1,
    };

    sg_apply_pipeline(vias.pipeline);
    sg_apply_bindings(&vias.bindings);
    sg_apply_uniforms(0, camera);

    sg_apply_uniforms(1, &SG_RANGE(copper));
    sg_draw(0, 6, vias.count);

    // Draw the drill holes after all copper, including overlapping tracks.
    sg_apply_uniforms(1, &SG_RANGE(holes));
    sg_draw(0, 6, vias.count);
}

void geometry_renderer_draw(float viewport_width, float viewport_height, const camera_t *camera,
                            const float background_rgb[3]) {
    if (viewport_width <= 0.0f || viewport_height <= 0.0f) {
        return;
    }
    const int32_t origin_x = (int32_t)camera->x;
    const int32_t origin_y = (int32_t)camera->y;
    const camera_uniforms uniforms = {
        .viewport = { viewport_width, viewport_height },
        .origin = { origin_x, origin_y },
        .fraction = { (float)(camera->x - origin_x), (float)(camera->y - origin_y) },
        .zoom = (float)camera->zoom,
    };
    draw_batch(&fill_lines, &SG_RANGE(uniforms));
    draw_batch(&lines, &SG_RANGE(uniforms));
    draw_batch(&arcs, &SG_RANGE(uniforms));
    draw_batch(&shapes, &SG_RANGE(uniforms));
    draw_vias(&SG_RANGE(uniforms), background_rgb);
}
