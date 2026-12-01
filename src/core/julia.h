#ifndef FRACTUS_X64_CORE_JULIA_H
#define FRACTUS_X64_CORE_JULIA_H

#include "core/precision.h"
#include "core/progress.h"
#include "platform/framebuffer.h"
#include "platform/types.h"

typedef enum fractus_julia_color_mode {
    FRACTUS_JULIA_COLOR_ESCAPE = 0,
    FRACTUS_JULIA_COLOR_SMOOTH
} fractus_julia_color_mode;

typedef struct fractus_julia_params {
    double xmin;
    double xmax;
    double ymin;
    double ymax;
    double constant_real;
    double constant_imag;
    uint32_t max_iterations;
    double escape_radius_squared;
    uint8_t inside_color_index;
    uint16_t palette_offset;
    uint16_t palette_span;
    fractus_julia_color_mode color_mode;
    fractus_hp_window precise;
} fractus_julia_params;

typedef enum fractus_julia_dem_color_mode {
    FRACTUS_JULIA_DEM_COLOR_BOUNDARY = 0,
    FRACTUS_JULIA_DEM_COLOR_GRADIENT
} fractus_julia_dem_color_mode;

typedef struct fractus_julia_dem_params {
    double xmin;
    double xmax;
    double ymin;
    double ymax;
    double constant_real;
    double constant_imag;
    uint32_t max_iterations;
    double escape_radius_squared;
    uint8_t inside_color_index;
    uint16_t palette_offset;
    uint16_t palette_span;
    fractus_julia_dem_color_mode color_mode;
    fractus_hp_window precise;
} fractus_julia_dem_params;

fractus_status fractus_fractal_render_julia(
    fractus_framebuffer *framebuffer,
    const fractus_julia_params *params);

fractus_status fractus_fractal_render_julia_with_progress(
    fractus_framebuffer *framebuffer,
    const fractus_julia_params *params,
    const fractus_render_progress *progress);

fractus_status fractus_fractal_render_julia_dem(
    fractus_framebuffer *framebuffer,
    const fractus_julia_dem_params *params);

fractus_status fractus_fractal_render_julia_dem_with_progress(
    fractus_framebuffer *framebuffer,
    const fractus_julia_dem_params *params,
    const fractus_render_progress *progress);

int fractus_julia_precision_paths_match(void);

#endif
