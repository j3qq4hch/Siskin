#define TEST_DATA_IMPLEMENTATION
#include "test_data.h"

static bool load_test_fill_lines(scene_t *scene) {
    enum {
        FILL_X = 1000,          // Next to the original demo, in um.
        FILL_Y = 0,
        FILL_SIZE = 50000,      // 50 mm.
        FILL_WIDTH = 100,       // 0.1 mm.
        FILL_PITCH = FILL_WIDTH,
        FILL_LINE_COUNT = FILL_SIZE / FILL_PITCH,
    };

    line_t lines[FILL_LINE_COUNT];
    for (int i = 0; i < FILL_LINE_COUNT; ++i) {
        const int32_t y = FILL_Y + FILL_WIDTH / 2 + i * FILL_PITCH;
        // Account for round caps so the strokes span exactly 50 mm.
        lines[i] = (line_t){
            .start = { FILL_X + FILL_WIDTH / 2, y },
            .end = { FILL_X + FILL_SIZE - FILL_WIDTH / 2, y },
            .width = FILL_WIDTH,
        };
    }
    return scene_set_fill_lines(scene, lines, FILL_LINE_COUNT);
}

bool test_data_load(scene_t *scene) {
    scene_t loaded = { .settings = scene->settings };
    if (!scene_set_lines(&loaded, test_lines, test_line_count) ||
        !load_test_fill_lines(&loaded) ||
        !scene_set_arcs(&loaded, test_arcs, test_arc_count) ||
        !scene_set_shapes(&loaded, test_shapes, test_shape_count) ||
        !scene_set_vias(&loaded, test_vias, test_via_count)) {
        scene_destroy(&loaded);
        return false;
    }
    scene_destroy(scene);
    *scene = loaded;
    return true;
}
