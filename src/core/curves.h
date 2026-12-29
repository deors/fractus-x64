#ifndef FRACTUS_CORE_CURVES_H
#define FRACTUS_CORE_CURVES_H

#include "core/attractors.h"

#define FRACTUS_KOCH_MAX_LEVEL 10
#define FRACTUS_CURVE_MAX_WIDTH 10

typedef struct fractus_curve_params {
    int32_t level, width;
    fractus_flow_projection projection;
    double angles[3];
    fractus_attractor_window window;
} fractus_curve_params;

fractus_status fractus_render_koch(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

#endif
