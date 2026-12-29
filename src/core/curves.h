#ifndef FRACTUS_CORE_CURVES_H
#define FRACTUS_CORE_CURVES_H

#include "core/attractors.h"

#define FRACTUS_KOCH_MAX_LEVEL 24
#define FRACTUS_TRIANGLE_MAX_LEVEL 36
#define FRACTUS_CARPET_MAX_LEVEL 20
#define FRACTUS_DRAGON_MAX_LEVEL 60
#define FRACTUS_PEANO_MAX_LEVEL 20
#define FRACTUS_HILBERT_2D_MAX_LEVEL 31
#define FRACTUS_HILBERT_3D_MAX_LEVEL 12
#define FRACTUS_GOSPER_MAX_LEVEL 22
#define FRACTUS_LEVY_MAX_LEVEL 60
#define FRACTUS_CURVE_MAX_WIDTH 10

typedef struct fractus_curve_params {
    int32_t level, width;
    fractus_flow_projection projection;
    double angles[3];
    fractus_attractor_window window;
} fractus_curve_params;

fractus_status fractus_render_koch(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

fractus_status fractus_render_sierpinski_triangle(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

fractus_status fractus_render_sierpinski_carpet(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

fractus_status fractus_render_heighway_dragon(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

fractus_status fractus_render_peano(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

fractus_status fractus_render_hilbert_2d(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

fractus_status fractus_render_hilbert_3d(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

fractus_status fractus_render_gosper(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

fractus_status fractus_render_levy_c(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

#endif
