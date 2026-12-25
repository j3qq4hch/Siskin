#ifndef SISKIN_TEST_DATA_H
#define SISKIN_TEST_DATA_H

#include "scene.h"

bool test_data_load(scene_t *scene);

// Define TEST_DATA_IMPLEMENTATION before including this header in exactly one C file.
extern const line_t test_lines[];
extern const arc_t test_arcs[];
extern const shape_t test_shapes[];
extern const via_t test_vias[];

extern const int test_line_count;
extern const int test_arc_count;
extern const int test_shape_count;
extern const int test_via_count;

#ifdef TEST_DATA_IMPLEMENTATION

const line_t test_lines[] = {
    { .start = {40, 550}, .end = {190, 550}, .width = 20 },
    { .start = {40, 510}, .end = {190, 510}, .width = 0 },
    { .start = {240, 510}, .end = {350, 550}, .width = 10 },
    { .start = {420, 530}, .end = {420, 530}, .width = 30 },
    { .start = {490, 500}, .end = {490, 560}, .width = 5 },
};

const arc_t test_arcs[] = {
    { .start = {70, 390}, .end = {170, 390}, .curve = 90000, .width = 12 },
    { .start = {210, 390}, .end = {310, 390}, .curve = -90000, .width = 12 },
    { .start = {350, 405}, .end = {450, 405}, .curve = 180000, .width = 10 },
    { .start = {510, 365}, .end = {570, 365}, .curve = -270000, .width = 10 },
    { .start = {660, 435}, .end = {720, 435}, .curve = 270000, .width = 10 },
    { .start = {40, 300}, .end = {190, 300}, .curve = 15000, .width = 0 },
    { .start = {230, 300}, .end = {360, 310}, .curve = 1000, .width = 4 },
};

const shape_t test_shapes[] = {
    { .center = {100, 205}, .width = 110, .height = 60 },
    { .center = {250, 205}, .width = 110, .height = 55, .rot = 30000, .roundness = 50 },
    { .center = {400, 205}, .width = 120, .height = 45, .roundness = 100 },
    { .center = {550, 205}, .width = 70, .height = 70, .roundness = 100 },
    { .center = {700, 205}, .width = 100, .height = 55, .rot = 315000, .outline = 8 },
    { .center = {100, 80}, .width = 80, .height = 80, .roundness = 100, .outline = 10 },
    { .center = {250, 80}, .width = 110, .height = 55, .rot = 15000, .roundness = 50, .outline = 6 },
    { .center = {400, 80}, .width = 120, .height = 45, .roundness = 100, .outline = 6 },
    { .center = {550, 80}, .width = 80, .height = 35, .rot = 45000, .roundness = 100 },
    { .center = {700, 80}, .width = 65, .height = 65, .outline = 10 },
};

const via_t test_vias[] = {
    { .center = {125, 550}, .diameter = 30, .drill = 12 },
    { .center = {550, 530}, .diameter = 30, .drill = 12 },
    { .center = {610, 530}, .diameter = 45, .drill = 20 },
    { .center = {680, 530}, .diameter = 60, .drill = 30 },
    { .center = {755, 530}, .diameter = 40, .drill = 10 },
};

const int test_line_count = sizeof test_lines / sizeof test_lines[0];
const int test_arc_count = sizeof test_arcs / sizeof test_arcs[0];
const int test_shape_count = sizeof test_shapes / sizeof test_shapes[0];
const int test_via_count = sizeof test_vias / sizeof test_vias[0];

#endif // TEST_DATA_IMPLEMENTATION
#endif // SISKIN_TEST_DATA_H
