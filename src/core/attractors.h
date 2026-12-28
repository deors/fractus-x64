#ifndef FRACTUS_X64_CORE_ATTRACTORS_H
#define FRACTUS_X64_CORE_ATTRACTORS_H

#include "base/framebuffer.h"
#include "base/types.h"
#include "core/progress.h"

typedef enum fractus_flow_projection {
    FRACTUS_FLOW_PROJECTION_XZ = 0,
    FRACTUS_FLOW_PROJECTION_XY,
    FRACTUS_FLOW_PROJECTION_YZ,
    FRACTUS_FLOW_PROJECTION_CUSTOM
} fractus_flow_projection;

typedef struct fractus_attractor_window {
    int enabled;
    double xmin, xmax, ymin, ymax;
} fractus_attractor_window;

int fractus_attractor_window_valid(const fractus_attractor_window *window);

typedef enum fractus_flow_kind {
    FRACTUS_FLOW_LORENZ, FRACTUS_FLOW_ROSSLER, FRACTUS_FLOW_AIZAWA, FRACTUS_FLOW_THOMAS, FRACTUS_FLOW_HALVORSEN, FRACTUS_FLOW_CHUA, FRACTUS_FLOW_DUFFING, FRACTUS_FLOW_CHEN, FRACTUS_FLOW_DADRAS, FRACTUS_FLOW_SPROTT_F
} fractus_flow_kind;

typedef struct fractus_attractor_3d_params {
    double sigma;
    double rho;
    double beta;
    double dt;
    uint32_t iterations;
    fractus_flow_projection projection;
    double rot_x;
    double rot_y;
    double rot_z;
    uint16_t palette_offset;
    uint16_t palette_span;
    fractus_attractor_window window;
    /* Rössler and Aizawa use sigma, rho and beta for a, b and c. Thomas uses rho for b, Halvorsen uses sigma for a. */
    /* Chua stores alpha in sigma and beta in rho. */
    /* Duffing uses sigma, rho, beta, d for a, b, c, d and e for the phase in degrees. */
    fractus_flow_kind kind;
    double d, e, f;
} fractus_attractor_3d_params;

typedef struct fractus_flow_cache {
    struct fractus_flow_sample *samples;
    struct fractus_flow_trail *trail;
    fractus_attractor_3d_params source;
    double z_center;
    double initial_state[3];
} fractus_flow_cache;

int fractus_flow_draw_trail(fractus_framebuffer *fb, const fractus_attractor_3d_params *camera,
    fractus_flow_cache *cache, uint64_t now_ms);
void fractus_flow_reset_trail(fractus_flow_cache *cache);
void fractus_flow_cache_clear(fractus_flow_cache *cache);
fractus_status fractus_flow_render_cached(
    fractus_framebuffer *framebuffer, const fractus_attractor_3d_params *params,
    fractus_attractor_window *visible, fractus_flow_cache *cache);

fractus_status fractus_fractal_render_flow_view(
    fractus_framebuffer *framebuffer, const fractus_attractor_3d_params *params,
    fractus_attractor_window *visible);

void fractus_flow_project_point_3d(
    double x,
    double y,
    double z,
    double rot_x_deg,
    double rot_y_deg,
    double rot_z_deg,
    double *out_u,
    double *out_v);

fractus_status fractus_fractal_render_flow(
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
    FRACTUS_MAP_LOZI,
    FRACTUS_MAP_DUFFING,
    FRACTUS_MAP_FIELD_GOLUBITSKY
} fractus_map_kind;

static inline int fractus_map_has_at_least_four_coefficients(fractus_map_kind kind)
{
    return kind == FRACTUS_MAP_FIELD_GOLUBITSKY || kind == FRACTUS_MAP_PETER_DE_JONG || kind == FRACTUS_MAP_PICKOVER ||
           kind == FRACTUS_MAP_TINKERBELL || kind == FRACTUS_MAP_SVENSSON || kind == FRACTUS_MAP_DUFFING;
}

typedef struct fractus_attractor_2d_params {
    /* Hénon: a, b. Ikeda: contraction u and phase in radians. */
    /* Duffing: damping a, drive amplitude b, angular frequency c, linear term d. */
    double a, b;
    double x0, y0;
    uint32_t burn_in;
    uint64_t iterations;
    uint16_t palette_offset, palette_span;
    fractus_attractor_window window;
    fractus_map_kind kind;
    double mu;
    double c, d;
    double phase_deg;
    int continuous;
    /* Field-Golubitsky uses a, b, c, d for lambda, alpha, beta, gamma. */
    double omega;
    int32_t symmetry;
} fractus_attractor_2d_params;

typedef struct fractus_duffing_cache fractus_duffing_cache;
void fractus_duffing_cache_clear(fractus_duffing_cache **cache);
fractus_status fractus_duffing_render(fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible, fractus_duffing_cache **cache);

#define FRACTUS_ICON_MIN_ORDER 2
#define FRACTUS_ICON_MAX_ORDER 32
#define FRACTUS_MAP_MIN_EXPONENT 2
#define FRACTUS_MAP_MAX_EXPONENT 12
#define FRACTUS_MAP_MAX_STEPS UINT64_C(1000000000000)
#define FRACTUS_MAP_MAX_BURN_IN 1000000u

fractus_status fractus_fractal_render_map_progress(
    fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible);

typedef struct fractus_map_trail fractus_map_trail;
int fractus_map_draw_trail(fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    fractus_map_trail **trail, uint64_t now_ms, int new_background);
void fractus_map_stop_trail(fractus_framebuffer *fb, fractus_map_trail **trail);

int fractus_map_valid(const fractus_attractor_2d_params *params);
fractus_status fractus_fractal_render_map(
    fractus_framebuffer *framebuffer, const fractus_attractor_2d_params *params);

#endif
