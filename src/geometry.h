#ifndef SISKIN_GEOMETRY_H
#define SISKIN_GEOMETRY_H

#include <stdint.h>

// Linear coordinates, distances and dimensions are integer micrometers (um).
// int32_t can represent -2,147,483,648 to +2,147,483,647 um.
// Siskin's coordinate domain is restricted to -10,000,000..+10,000,000 um
// on each axis (a 20 m x 20 m canvas). X grows rightward, Y upward.
// Widths, heights and stroke thicknesses are nonnegative, at most 10,000,000 um.
// Coordinate differences fit int32_t; squared distances fit int64_t.
// Angles are integer millidegrees; roundness is an integer percentage.
// See Siskin_spec/units.md.

typedef struct {
    int32_t x, y;
} point_t;

typedef struct {
    point_t start, end;
    int32_t width; // Stroke width in um; 0 means a hairline.
} line_t;

typedef struct {
    point_t start, end;
    int32_t curve; // Signed sweep in millidegrees, -359999..359999, excluding 0.
    int32_t width; // Stroke width in um.
} arc_t;

typedef struct {
    point_t center;
    int32_t width, height; // Full dimensions in um before rotation.
    int32_t rot;          // Rotation in millidegrees, 0..359999.
    uint32_t roundness; // 0..100 percent of maximum corner radius.
    int32_t outline;    // 0 for a filled shape; otherwise stroke width in um.
} shape_t;

typedef struct {
    point_t center;
    int32_t diameter; // Outer copper diameter in um.
    int32_t drill;    // Finished hole diameter in um.
} via_t;

#endif
