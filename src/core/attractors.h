#ifndef FRACTUS_X64_CORE_ATTRACTORS_H
#define FRACTUS_X64_CORE_ATTRACTORS_H

#include "base/framebuffer.h"
#include "base/types.h"
#include "core/progress.h"

typedef enum fractus_lorenz_projection {
    FRACTUS_LORENZ_PROJECTION_XZ = 0,
    FRACTUS_LORENZ_PROJECTION_XY,
    FRACTUS_LORENZ_PROJECTION_YZ,
    FRACTUS_LORENZ_PROJECTION_CUSTOM
} fractus_lorenz_projection;

typedef struct fractus_attractor_window {
    int enabled;
    double xmin, xmax, ymin, ymax;
} fractus_attractor_window;

int fractus_attractor_window_valid(const fractus_attractor_window *window);

typedef enum fractus_flow_kind {
    FRACTUS_FLOW_LORENZ, FRACTUS_FLOW_ROSSLER, FRACTUS_FLOW_AIZAWA, FRACTUS_FLOW_THOMAS, FRACTUS_FLOW_HALVORSEN
} fractus_flow_kind;

typedef struct fractus_attractor_3d_params {
    double sigma;
    double rho;
    double beta;
    double dt;
    uint32_t iterations;
    fractus_lorenz_projection projection;
    double rot_x;
    double rot_y;
    double rot_z;
    uint16_t palette_offset;
    uint16_t palette_span;
    fractus_attractor_window window;
    /* Rössler and Aizawa use sigma, rho and beta for a, b and c. Thomas uses rho for b, Halvorsen uses sigma for a. */
    fractus_flow_kind kind;
    double d, e, f;
} fractus_attractor_3d_params;

typedef struct fractus_lorenz_cache {
    struct fractus_lorenz_sample *samples;
    struct fractus_lorenz_trail *trail;
    fractus_attractor_3d_params source;
    double z_center;
} fractus_lorenz_cache;

int fractus_lorenz_draw_trail(fractus_framebuffer *fb, const fractus_attractor_3d_params *camera,
    fractus_lorenz_cache *cache, uint64_t now_ms);
void fractus_lorenz_reset_trail(fractus_lorenz_cache *cache);
void fractus_lorenz_cache_clear(fractus_lorenz_cache *cache);
fractus_status fractus_lorenz_render_cached(
    fractus_framebuffer *framebuffer, const fractus_attractor_3d_params *params,
    fractus_attractor_window *visible, fractus_lorenz_cache *cache);

fractus_status fractus_fractal_render_lorenz_view(
    fractus_framebuffer *framebuffer, const fractus_attractor_3d_params *params,
    fractus_attractor_window *visible);

void fractus_lorenz_project_point_3d(
    double x,
    double y,
    double z,
    double rot_x_deg,
    double rot_y_deg,
    double rot_z_deg,
    double *out_u,
    double *out_v);

fractus_status fractus_fractal_render_lorenz(
    fractus_framebuffer *framebuffer,
    const fractus_attractor_3d_params *params);

typedef enum fractus_map_kind {
    FRACTUS_MAP_HENON,
    FRACTUS_MAP_IKEDA,
    FRACTUS_MAP_GUMOWSKI_MIRA,
    FRACTUS_MAP_PETER_DE_JONG,
    FRACTUS_MAP_PICKOVER,
    FRACTUS_MAP_TINKERBELL,
    FRACTUS_MAP_SVENSSON,
    FRACTUS_MAP_LOZI
} fractus_map_kind;

static inline int fractus_map_has_four_coefficients(fractus_map_kind kind)
{
    return kind == FRACTUS_MAP_PETER_DE_JONG || kind == FRACTUS_MAP_PICKOVER ||
           kind == FRACTUS_MAP_TINKERBELL || kind == FRACTUS_MAP_SVENSSON;
}

typedef struct fractus_attractor_2d_params {
    /* Hénon: a, b. Ikeda: contraction u and phase in radians. */
    double a, b;
    double x0, y0;
    uint32_t burn_in;
    uint64_t iterations;
    uint16_t palette_offset, palette_span;
    fractus_attractor_window window;
    fractus_map_kind kind;
    double mu;
    double c, d;
} fractus_attractor_2d_params;

#define FRACTUS_HENON_MIN_EXPONENT 2
#define FRACTUS_HENON_MAX_EXPONENT 12
#define FRACTUS_HENON_MAX_STEPS UINT64_C(1000000000000)
#define FRACTUS_HENON_MAX_BURN_IN 1000000u

fractus_status fractus_fractal_render_henon_progress(
    fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

typedef struct fractus_map_trail fractus_map_trail;
int fractus_map_draw_trail(fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    fractus_map_trail **trail, uint64_t now_ms, int new_background);
void fractus_map_stop_trail(fractus_framebuffer *fb, fractus_map_trail **trail);

int fractus_henon_valid(const fractus_attractor_2d_params *params);
fractus_status fractus_fractal_render_henon(
    fractus_framebuffer *framebuffer, const fractus_attractor_2d_params *params);

#endif
