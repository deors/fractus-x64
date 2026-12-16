#ifndef FRACTUS_CORE_JULIA_ANIMATION_H
#define FRACTUS_CORE_JULIA_ANIMATION_H

#include "base/types.h"

typedef enum fractus_julia_path {
    FRACTUS_JULIA_LINEAR,
    FRACTUS_JULIA_CIRCULAR,
    FRACTUS_JULIA_ELLIPTICAL,
    FRACTUS_JULIA_PATH_COUNT
} fractus_julia_path;

/* Stable record order. Coordinates and radii use units of 0.0001. */
#define FRACTUS_ANIMATION_SCALE 10000
#define FRACTUS_ANIMATION_LIMIT 30000
#define FRACTUS_ANIMATION_MAX_SECONDS 600
typedef enum fractus_animation_value {
    FRACTUS_START_REAL, FRACTUS_START_IMAG,
    FRACTUS_END_REAL, FRACTUS_END_IMAG,
    FRACTUS_CENTER_REAL, FRACTUS_CENTER_IMAG,
    FRACTUS_CIRCLE_RADIUS, FRACTUS_RADIUS_X, FRACTUS_RADIUS_Y,
    FRACTUS_ANIMATION_VALUE_COUNT
} fractus_animation_value;

typedef struct fractus_julia_animation {
    uint8_t reverse;
    uint8_t repeat;
    uint8_t ping_pong;
    int16_t seconds;
    int16_t values[FRACTUS_ANIMATION_VALUE_COUNT];
} fractus_julia_animation;

fractus_status fractus_julia_sample_path(
    fractus_julia_path path, const fractus_julia_animation *a, uint32_t frame, uint32_t count,
    double *real, double *imag);

#endif
