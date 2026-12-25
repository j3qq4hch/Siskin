#ifndef SISKIN_SHADERS_H
#define SISKIN_SHADERS_H

// Define SHADERS_IMPLEMENTATION before including this header in exactly one C file.
extern const char line_vertex_source[];
extern const char line_fragment_source[];
extern const char fill_line_fragment_source[];
extern const char arc_vertex_source[];
extern const char arc_fragment_source[];
extern const char shape_vertex_source[];
extern const char shape_fragment_source[];
extern const char via_vertex_source[];
extern const char via_fragment_source[];
extern const char hud_vertex_source[];
extern const char hud_fragment_source[];

#ifdef SHADERS_IMPLEMENTATION

// Subtract the integer camera origin before converting to float so panning
// near large world coordinates retains precision at high zoom levels.
#define CAMERA_GLSL \
    "uniform vec2 viewport;\n" \
    "uniform ivec2 camera_origin;\n" \
    "uniform vec2 camera_fraction;\n" \
    "uniform float camera_zoom;\n" \
    "vec2 world_to_screen(ivec2 position) {\n" \
    "    return (vec2(position - camera_origin) - camera_fraction) * camera_zoom;\n" \
    "}\n"

const char line_vertex_source[] =
    "#version 330 core\n"
    "layout(location = 0) in ivec2 line_start;\n"
    "layout(location = 1) in ivec2 line_end;\n"
    "layout(location = 2) in int line_width;\n"
    CAMERA_GLSL
    "out vec2 local_position;\n"
    "flat out float segment_length;\n"
    "flat out float radius;\n"
    "const vec2 corners[6] = vec2[6](\n"
    "    vec2(0, -1), vec2(1, -1), vec2(1, 1),\n"
    "    vec2(0, -1), vec2(1,  1), vec2(0, 1));\n"
    "void main() {\n"
    "    vec2 corner = corners[gl_VertexID];\n"
    "    vec2 delta = vec2(line_end - line_start) * camera_zoom;\n"
    "    segment_length = length(delta);\n"
    "    vec2 direction = segment_length > 0.0 ? delta / segment_length : vec2(1.0, 0.0);\n"
    "    vec2 normal = vec2(-direction.y, direction.x);\n"
    "    radius = line_width == 0 ? 0.5 : float(line_width) * camera_zoom * 0.5;\n"
    "    float extent = radius + 1.0;\n"
    "    local_position = vec2(mix(-extent, segment_length + extent, corner.x),\n"
    "                          corner.y * extent);\n"
    "    vec2 offset = direction * local_position.x + normal * local_position.y;\n"
    "    gl_Position = vec4((world_to_screen(line_start) + offset) * 2.0 / viewport - 1.0, 0.0, 1.0);\n"
    "}\n";

const char line_fragment_source[] =
    "#version 330 core\n"
    "in vec2 local_position;\n"
    "flat in float segment_length;\n"
    "flat in float radius;\n"
    "out vec4 color;\n"
    "void main() {\n"
    "    float closest_x = clamp(local_position.x, 0.0, segment_length);\n"
    "    float distance_to_segment = length(local_position - vec2(closest_x, 0.0));\n"
    "    float coverage = 1.0 - smoothstep(radius - 0.5, radius + 0.5, distance_to_segment);\n"
    "    color = vec4(0.20, 0.85, 1.0, coverage);\n"
    "}\n";

const char fill_line_fragment_source[] =
    "#version 330 core\n"
    "in vec2 local_position;\n"
    "flat in float segment_length;\n"
    "flat in float radius;\n"
    "out vec4 color;\n"
    "void main() {\n"
    "    float closest_x = clamp(local_position.x, 0.0, segment_length);\n"
    "    float distance_to_segment = length(local_position - vec2(closest_x, 0.0));\n"
    // Cover numerical cracks between touching strokes, even at very small scales.
    "    float tolerance = max(0.001, radius * 0.000002);\n"
    "    float coverage = step(distance_to_segment, radius + tolerance);\n"
    "    color = vec4(0.20, 0.85, 1.0, coverage);\n"
    "}\n";

const char arc_vertex_source[] =
    "#version 330 core\n"
    "layout(location = 0) in ivec2 arc_start;\n"
    "layout(location = 1) in ivec2 arc_end;\n"
    "layout(location = 2) in int curve;\n"
    "layout(location = 3) in int arc_width;\n"
    CAMERA_GLSL
    "out vec2 local_position;\n"
    "flat out vec3 arc_params;\n" // Half chord, sine and cosine of half sweep.
    "flat out float stroke_radius;\n"
    "const vec2 corners[6] = vec2[6](\n"
    "    vec2(0, 0), vec2(1, 0), vec2(1, 1),\n"
    "    vec2(0, 0), vec2(1, 1), vec2(0, 1));\n"
    "void main() {\n"
    "    vec2 delta = vec2(arc_end - arc_start) * camera_zoom;\n"
    "    float chord_length = length(delta);\n"
    "    if (chord_length == 0.0 || curve == 0 || curve <= -360000 || curve >= 360000) {\n"
    "        gl_Position = vec4(2.0, 2.0, 0.0, 1.0);\n"
    "        return;\n"
    "    }\n"
    "    vec2 direction = delta / chord_length;\n"
    "    vec2 normal = vec2(-direction.y, direction.x) * (curve > 0 ? 1.0 : -1.0);\n"
    "    vec2 midpoint = world_to_screen(arc_start) + delta * 0.5;\n"
    "    float half_chord = chord_length * 0.5;\n"
    "    int sweep = abs(curve);\n"
    "    bool major_arc = sweep > 180000;\n"
    // Use the complementary angle for major arcs to retain precision near 360 degrees.
    "    float half_angle = radians(float(min(sweep, 360000 - sweep)) * 0.0005);\n"
    "    float s = sin(half_angle);\n"
    "    float c = max(cos(half_angle), 0.0) * (major_arc ? -1.0 : 1.0);\n"
    "    float radius = half_chord / s;\n"
    "    float sagitta = half_chord * (major_arc ? (1.0 - c) / s : s / (1.0 + c));\n"
    "    float x_extent = major_arc ? radius : half_chord;\n"
    "    stroke_radius = arc_width == 0 ? 0.5 : float(arc_width) * camera_zoom * 0.5;\n"
    "    arc_params = vec3(half_chord, s, c);\n"
    "    vec2 margin = vec2(stroke_radius + 1.0);\n"
    "    vec2 lower = vec2(-x_extent, -sagitta) - margin;\n"
    "    vec2 upper = vec2( x_extent, 0.0) + margin;\n"
    // Limit the rectangle to the viewport projected onto the chord axes.
    "    vec2 view_center = viewport * 0.5 - midpoint;\n"
    "    vec2 view_local = vec2(dot(view_center, direction), dot(view_center, normal));\n"
    "    vec2 view_extent = vec2(dot(viewport * 0.5, abs(direction)),\n"
    "                            dot(viewport * 0.5, abs(normal))) + vec2(1.0);\n"
    "    lower = max(lower, view_local - view_extent);\n"
    "    upper = min(upper, view_local + view_extent);\n"
    "    if (any(greaterThan(lower, upper))) {\n"
    "        gl_Position = vec4(2.0, 2.0, 0.0, 1.0);\n"
    "        return;\n"
    "    }\n"
    "    local_position = mix(lower, upper, corners[gl_VertexID]);\n"
    "    vec2 position = midpoint + direction * local_position.x + normal * local_position.y;\n"
    "    gl_Position = vec4(position * 2.0 / viewport - 1.0, 0.0, 1.0);\n"
    "}\n";

const char arc_fragment_source[] =
    "#version 330 core\n"
    "in vec2 local_position;\n"
    "flat in vec3 arc_params;\n"
    "flat in float stroke_radius;\n"
    "out vec4 color;\n"
    "void main() {\n"
    "    vec2 p = local_position;\n"
    "    float h = arc_params.x;\n"
    "    float s = arc_params.y;\n"
    "    float c = arc_params.z;\n"
    "    float distance_to_arc;\n"
    // Is the nearest point on the full circle within the arc sweep?
    "    if ((abs(p.x) - h) * c + p.y * s <= 0.0) {\n"
    // Rationalized radial distance avoids subtracting two large radii on shallow arcs.
    "        vec2 scaled_radial = vec2(p.x * s, p.y * s - h * c);\n"
    "        float numerator = (p.x - h) * (p.x + h) * s + p.y * (p.y * s - 2.0 * h * c);\n"
    "        distance_to_arc = abs(numerator / (length(scaled_radial) + h));\n"
    "    } else {\n"
    // Outside the sweep, the nearest endpoint forms the round cap.
    "        distance_to_arc = length(vec2(abs(p.x) - h, p.y));\n"
    "    }\n"
    "    float coverage = 1.0 - smoothstep(stroke_radius - 0.5, stroke_radius + 0.5, distance_to_arc);\n"
    "    color = vec4(0.20, 0.85, 1.0, coverage);\n"
    "}\n";

const char shape_vertex_source[] =
    "#version 330 core\n"
    "layout(location = 0) in ivec2 shape_center;\n"
    "layout(location = 1) in ivec2 shape_size;\n"
    "layout(location = 2) in int rotation;\n"
    "layout(location = 3) in uint roundness;\n"
    "layout(location = 4) in int outline;\n"
    CAMERA_GLSL
    "out vec2 local_position;\n"
    "flat out vec2 half_size;\n"
    "flat out float corner_radius;\n"
    "flat out float outline_radius;\n"
    "const vec2 corners[6] = vec2[6](\n"
    "    vec2(-1, -1), vec2(1, -1), vec2(1, 1),\n"
    "    vec2(-1, -1), vec2(1, 1), vec2(-1, 1));\n"
    "void main() {\n"
    "    half_size = vec2(shape_size) * camera_zoom * 0.5;\n"
    "    corner_radius = min(half_size.x, half_size.y) * float(roundness) * 0.01;\n"
    "    outline_radius = float(outline) * camera_zoom * 0.5;\n"
    "    local_position = corners[gl_VertexID] * (half_size + vec2(outline_radius + 1.0));\n"
    "    float angle = radians(float(rotation) * 0.001);\n"
    "    float c = cos(angle), s = sin(angle);\n"
    "    vec2 p = local_position;\n"
    "    vec2 position = world_to_screen(shape_center) + vec2(c * p.x - s * p.y, s * p.x + c * p.y);\n"
    "    gl_Position = vec4(position * 2.0 / viewport - 1.0, 0.0, 1.0);\n"
    "}\n";

const char shape_fragment_source[] =
    "#version 330 core\n"
    "in vec2 local_position;\n"
    "flat in vec2 half_size;\n"
    "flat in float corner_radius;\n"
    "flat in float outline_radius;\n"
    "out vec4 color;\n"
    "void main() {\n"
    // Signed distance to a rounded rectangle, negative inside the boundary.
    "    vec2 q = abs(local_position) - (half_size - vec2(corner_radius));\n"
    "    float d = length(max(q, vec2(0.0))) + min(max(q.x, q.y), 0.0) - corner_radius;\n"
    "    if (outline_radius > 0.0) {\n"
    "        d = abs(d) - outline_radius;\n"
    "    }\n"
    "    float coverage = 1.0 - smoothstep(-0.5, 0.5, d);\n"
    "    color = vec4(0.20, 0.85, 1.0, coverage);\n"
    "}\n";

const char via_vertex_source[] =
    "#version 330 core\n"
    "layout(location = 0) in ivec2 via_center;\n"
    "layout(location = 1) in int via_diameter;\n"
    "layout(location = 2) in int via_drill;\n"
    CAMERA_GLSL
    "uniform vec4 pass_color;\n"
    "uniform int hole_pass;\n"
    "out vec2 local_position;\n"
    "flat out float radius;\n"
    "flat out vec4 fill_color;\n"
    "const vec2 corners[6] = vec2[6](\n"
    "    vec2(-1, -1), vec2(1, -1), vec2(1, 1),\n"
    "    vec2(-1, -1), vec2(1, 1), vec2(-1, 1));\n"
    "void main() {\n"
    "    int diameter = hole_pass != 0 ? via_drill : via_diameter;\n"
    "    if (diameter <= 0) {\n"
    "        gl_Position = vec4(2.0, 2.0, 0.0, 1.0);\n"
    "        return;\n"
    "    }\n"
    "    radius = float(diameter) * camera_zoom * 0.5;\n"
    "    fill_color = pass_color;\n"
    "    local_position = corners[gl_VertexID] * (radius + 1.0);\n"
    "    vec2 position = world_to_screen(via_center) + local_position;\n"
    "    gl_Position = vec4(position * 2.0 / viewport - 1.0, 0.0, 1.0);\n"
    "}\n";

const char via_fragment_source[] =
    "#version 330 core\n"
    "in vec2 local_position;\n"
    "flat in float radius;\n"
    "flat in vec4 fill_color;\n"
    "out vec4 color;\n"
    "void main() {\n"
    "    float d = length(local_position) - radius;\n"
    "    float coverage = 1.0 - smoothstep(-0.5, 0.5, d);\n"
    "    color = vec4(fill_color.rgb, fill_color.a * coverage);\n"
    "}\n";

#undef CAMERA_GLSL

const char hud_vertex_source[] =
    "#version 330 core\n"
    "layout(location = 0) in vec4 rect;\n"
    "layout(location = 1) in vec4 tex_rect;\n"
    "layout(location = 2) in vec4 color;\n"
    "uniform vec2 viewport;\n"
    "out vec4 vertex_color;\n"
    "out vec2 uv;\n"
    "const vec2 corners[6] = vec2[6](\n"
    "    vec2(0, 0), vec2(1, 0), vec2(1, 1),\n"
    "    vec2(0, 0), vec2(1, 1), vec2(0, 1));\n"
    "void main() {\n"
    "    vec2 corner = corners[gl_VertexID];\n"
    "    vec2 position = mix(rect.xy, rect.zw, corner);\n"
    "    vec2 p = position * 2.0 / viewport - 1.0;\n"
    "    gl_Position = vec4(p.x, -p.y, 0.0, 1.0);\n"
    "    uv = mix(tex_rect.xy, tex_rect.zw, corner);\n"
    "    vertex_color = color;\n"
    "}\n";

const char hud_fragment_source[] =
    "#version 330 core\n"
    "in vec4 vertex_color;\n"
    "in vec2 uv;\n"
    "uniform sampler2D font_atlas;\n"
    "out vec4 color;\n"
    "void main() {\n"
    "    float coverage = texture(font_atlas, uv).r;\n"
    "    color = vec4(vertex_color.rgb, vertex_color.a * coverage);\n"
    "}\n";

#endif // SHADERS_IMPLEMENTATION
#endif // SISKIN_SHADERS_H
