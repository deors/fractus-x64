#ifndef FRACTUS_CORE_PLANE_H
#define FRACTUS_CORE_PLANE_H

#include "base/types.h"

/* Same pixel mapping as the complex-plane renderers: x grows right, y grows down. */
#define FRACTUS_PLANE_MANDELBROT_REFERENCE_SPAN (1.2 - (-2.4))
#define FRACTUS_PLANE_JULIA_REFERENCE_SPAN (1.8 - (-1.8))
#define FRACTUS_PLANE_BIOMORPH_REFERENCE_SPAN (2.0 - (-2.0))
#define FRACTUS_PLANE_WHEEL_ZOOM_STEP 1.25
#define FRACTUS_PLANE_MIN_SPAN 1e-12
#define FRACTUS_PLANE_MAX_SPAN 1e4

/* Restrict the segment parameter interval to the visible part of one axis. */
int fractus_plane_clip_axis(double a, double delta, double lo, double hi, double *start, double *end);

int fractus_plane_point_from_pixel(
    double xmin,
    double xmax,
    double ymin,
    double ymax,
    uint32_t width,
    uint32_t height,
    uint32_t x,
    uint32_t y,
    double *real_part,
    double *imag_part);
double fractus_plane_zoom_level(double reference_span, double current_span);
int fractus_plane_pan(
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    uint32_t width,
    uint32_t height,
    int32_t from_x,
    int32_t from_y,
    int32_t to_x,
    int32_t to_y);
int fractus_plane_zoom_at_pixel(
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    uint32_t width,
    uint32_t height,
    uint32_t x,
    uint32_t y,
    double steps);

#endif
