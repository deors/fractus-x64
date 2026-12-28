#include "core/attractors.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static void fractus_lorenz_rk4_step(
    double *x,
    double *y,
    double *z,
    double sigma,
    double rho,
    double beta,
    double dt)
{
    double k1x = sigma * (*y - *x);
    double k1y = *x * (rho - *z) - *y;
    double k1z = *x * *y - beta * *z;

    double x2 = *x + 0.5 * dt * k1x;
    double y2 = *y + 0.5 * dt * k1y;
    double z2 = *z + 0.5 * dt * k1z;
    double k2x = sigma * (y2 - x2);
    double k2y = x2 * (rho - z2) - y2;
    double k2z = x2 * y2 - beta * z2;

    double x3 = *x + 0.5 * dt * k2x;
    double y3 = *y + 0.5 * dt * k2y;
    double z3 = *z + 0.5 * dt * k2z;
    double k3x = sigma * (y3 - x3);
    double k3y = x3 * (rho - z3) - y3;
    double k3z = x3 * y3 - beta * z3;

    double x4 = *x + dt * k3x;
    double y4 = *y + dt * k3y;
    double z4 = *z + dt * k3z;
    double k4x = sigma * (y4 - x4);
    double k4y = x4 * (rho - z4) - y4;
    double k4z = x4 * y4 - beta * z4;

    *x += (dt / 6.0) * (k1x + 2.0 * k2x + 2.0 * k3x + k4x);
    *y += (dt / 6.0) * (k1y + 2.0 * k2y + 2.0 * k3y + k4y);
    *z += (dt / 6.0) * (k1z + 2.0 * k2z + 2.0 * k3z + k4z);
}

typedef struct orbit_xyz { double x, y, z; } orbit_xyz;

static orbit_xyz flow_rate(orbit_xyz p, const fractus_attractor_3d_params *params)
{
    double a = params->sigma, b = params->rho, c = params->beta;
    if (params->kind == FRACTUS_FLOW_DADRAS) {
        return (orbit_xyz){p.y - a * p.x + b * p.y * p.z,
            c * p.y - p.x * p.z + p.z, params->d * p.x * p.y - params->e * p.z};
    }
    if (params->kind == FRACTUS_FLOW_CHEN) {
        return (orbit_xyz){a * (p.y - p.x), (c - a) * p.x - p.x * p.z + c * p.y, p.x * p.y - b * p.z};
    }
    if (params->kind == FRACTUS_FLOW_CHUA) {
        /* Normalized Chua diode with breakpoints at +/-1. */
        const double inner = -8.0 / 7.0, outer = -5.0 / 7.0;
        double diode = outer * p.x + 0.5 * (inner - outer) * (fabs(p.x + 1) - fabs(p.x - 1));
        return (orbit_xyz){a * (p.y - p.x - diode), p.x - p.y + p.z, -b * p.y};
    }
    if (params->kind == FRACTUS_FLOW_SPROTT_F)
        return (orbit_xyz){p.y + p.z, -p.x + a * p.y, p.x * p.x - p.z};
    if (params->kind == FRACTUS_FLOW_HALVORSEN) {
        return (orbit_xyz){
            -a * p.x - 4.0 * (p.y + p.z) - p.y * p.y,
            -a * p.y - 4.0 * (p.z + p.x) - p.z * p.z,
            -a * p.z - 4.0 * (p.x + p.y) - p.x * p.x
        };
    }
    if (params->kind == FRACTUS_FLOW_THOMAS)
        return (orbit_xyz){sin(p.y) - b*p.x, sin(p.z) - b*p.y, sin(p.x) - b*p.z};
    if (params->kind == FRACTUS_FLOW_AIZAWA) {
        double x = p.x, y = p.y, z = p.z;
        return (orbit_xyz){
            (z - b) * x - params->d * y,
            params->d * x + (z - b) * y,
            c + a * z - z*z*z / 3.0 - (x*x + y*y) * (1.0 + params->e * z)
                + params->f * z * x*x*x
        };
    }
    return (orbit_xyz){-p.y - p.z, p.x + a * p.y, b + p.z * (p.x - c)};
}

static orbit_xyz advance(orbit_xyz p, orbit_xyz k, double dt)
{
    return (orbit_xyz){p.x + dt * k.x, p.y + dt * k.y, p.z + dt * k.z};
}

static void orbit_step(double *x, double *y, double *z, const fractus_attractor_3d_params *params)
{
    double a = params->sigma, b = params->rho, c = params->beta, dt = params->dt;
    if (params->kind == FRACTUS_FLOW_LORENZ) {
        fractus_lorenz_rk4_step(x, y, z, a, b, c, dt);
        return;
    }
    orbit_xyz p = {*x, *y, *z};
    orbit_xyz k1 = flow_rate(p, params);
    orbit_xyz k2 = flow_rate(advance(p, k1, dt / 2), params);
    orbit_xyz k3 = flow_rate(advance(p, k2, dt / 2), params);
    orbit_xyz k4 = flow_rate(advance(p, k3, dt), params);
    *x += dt / 6 * (k1.x + 2*k2.x + 2*k3.x + k4.x);
    *y += dt / 6 * (k1.y + 2*k2.y + 2*k3.y + k4.y);
    *z += dt / 6 * (k1.z + 2*k2.z + 2*k3.z + k4.z);
}

static orbit_xyz duffing_initial_state(const fractus_attractor_3d_params *params);
static void duffing_step(orbit_xyz *state, const fractus_attractor_3d_params *params);

/* Keep the oscillator state separate from its Cartesian display coordinates. */
static orbit_xyz flow_position(orbit_xyz state, const fractus_attractor_3d_params *params)
{
    if (params->kind != FRACTUS_FLOW_DUFFING) return state;
    double radius = 3.0 + state.x;
    double angle = state.z * (3.14159265358979323846 / 180);
    return (orbit_xyz){radius * cos(angle), radius * sin(angle), state.y};
}

static orbit_xyz next_position(orbit_xyz *state, const fractus_attractor_3d_params *params)
{
    if (params->kind == FRACTUS_FLOW_DUFFING) duffing_step(state, params);
    else orbit_step(&state->x, &state->y, &state->z, params);
    return flow_position(*state, params);
}

static void fractus_flow_plot_line(
    uint8_t *pixels,
    int32_t width,
    int32_t height,
    int32_t pitch,
    int32_t x0,
    int32_t y0,
    int32_t x1,
    int32_t y1,
    uint8_t color)
{
    int32_t dx = abs(x1 - x0);
    int32_t dy = -abs(y1 - y0);
    int32_t sx = (x0 < x1) ? 1 : -1;
    int32_t sy = (y0 < y1) ? 1 : -1;
    int32_t err = dx + dy;

    while (1) {
        if (x0 >= 0 && x0 < width && y0 >= 0 && y0 < height) {
            const size_t idx = (size_t)y0 * (size_t)pitch + (size_t)x0;
            pixels[idx] = color;
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        {
            int32_t e2 = 2 * err;
            if (e2 >= dy) {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y0 += sy;
            }
        }
    }
}

void fractus_flow_project_point_3d(
    double x,
    double y,
    double z,
    double rot_x_deg,
    double rot_y_deg,
    double rot_z_deg,
    double *out_u,
    double *out_v)
{
    const double deg_to_rad = 3.14159265358979323846 / 180.0;
    double a = rot_x_deg * deg_to_rad;
    double b = rot_y_deg * deg_to_rad;
    double c = rot_z_deg * deg_to_rad;

    /* 1. Yaw around Z axis */
    double x1 = x * cos(b) - y * sin(b);
    double y1 = x * sin(b) + y * cos(b);
    double z1 = z;

    /* 2. Pitch around X axis */
    double x2 = x1;
    double z2 = y1 * sin(a) + z1 * cos(a);

    /* 3. Roll in screen plane */
    double u = x2 * cos(c) - z2 * sin(c);
    double v = x2 * sin(c) + z2 * cos(c);

    if (out_u != NULL) {
        *out_u = u;
    }
    if (out_v != NULL) {
        *out_v = v;
    }
}

typedef struct projected_point {
    double x, y;
} projected_point;

static projected_point flow_project(const fractus_attractor_3d_params *params,
    double x, double y, double z, double z_center)
{
    projected_point p;
    switch (params->projection) {
    case FRACTUS_FLOW_PROJECTION_XY: return (projected_point){x, y};
    case FRACTUS_FLOW_PROJECTION_YZ: return (projected_point){y, z};
    case FRACTUS_FLOW_PROJECTION_CUSTOM:
        fractus_flow_project_point_3d(x, y, z - z_center,
            params->rot_x, params->rot_y, params->rot_z, &p.x, &p.y);
        return p;
    default: return (projected_point){x, z};
    }
}

/* Clip the segment in projected coordinates before converting to integer pixels. */
static int clip_axis(double a, double delta, double lo, double hi, double *start, double *end)
{
    if (!isfinite(a) || !isfinite(delta)) return 0;
    if (delta == 0) return a >= lo && a <= hi;
    double t0 = (lo - a) / delta, t1 = (hi - a) / delta;
    *start = fmax(*start, fmin(t0, t1));
    *end = fmin(*end, fmax(t0, t1));
    return *start <= *end;
}

static double window_pixel(double value, double minimum, double maximum, double extent)
{
    return round((value - minimum) / (maximum - minimum) * extent);
}

static void flow_segment(fractus_framebuffer *fb, const fractus_attractor_window *v,
    projected_point a, projected_point b, uint8_t color)
{
    double start = 0, end = 1, dx = b.x - a.x, dy = b.y - a.y;
    if (!clip_axis(a.x, dx, v->xmin, v->xmax, &start, &end) ||
        !clip_axis(a.y, dy, v->ymin, v->ymax, &start, &end)) return;
    double w = fb->size.width - 1u, h = fb->size.height - 1u;
    double x0 = fmax(v->xmin, fmin(v->xmax, a.x + start * dx));
    double x1 = fmax(v->xmin, fmin(v->xmax, a.x + end * dx));
    double y0 = fmax(v->ymin, fmin(v->ymax, a.y + start * dy));
    double y1 = fmax(v->ymin, fmin(v->ymax, a.y + end * dy));
    fractus_flow_plot_line(fb->index_pixels, (int32_t)fb->size.width, (int32_t)fb->size.height,
        (int32_t)fb->pitch_pixels,
        (int32_t)window_pixel(x0, v->xmin, v->xmax, w),
        (int32_t)window_pixel(y0, v->ymax, v->ymin, h),
        (int32_t)window_pixel(x1, v->xmin, v->xmax, w),
        (int32_t)window_pixel(y1, v->ymax, v->ymin, h), color);
}

fractus_status fractus_fractal_render_flow(
    fractus_framebuffer *framebuffer,
    const fractus_attractor_3d_params *params)
{
    return fractus_fractal_render_flow_view(framebuffer, params, NULL);
}

typedef struct fractus_flow_sample {
    double x, y, z;
    uint8_t color;
} fractus_flow_sample;

typedef struct fractus_flow_trail {
    uint64_t last_ms;
    double remainder;
    uint32_t length, first, used;
    orbit_xyz state;
    fractus_flow_sample points[];
} fractus_flow_trail;

void fractus_flow_reset_trail(fractus_flow_cache *cache)
{
    free(cache->trail);
    cache->trail = NULL;
}

void fractus_flow_cache_clear(fractus_flow_cache *cache)
{
    fractus_flow_reset_trail(cache);
    free(cache->samples);
    *cache = (fractus_flow_cache){0};
}

static int same_orbit(const fractus_attractor_3d_params *a, const fractus_attractor_3d_params *b)
{
    return a->kind == b->kind && a->d == b->d && a->e == b->e && a->f == b->f &&
         a->sigma == b->sigma && a->rho == b->rho && a->beta == b->beta &&
        a->dt == b->dt && a->iterations == b->iterations &&
        a->palette_offset == b->palette_offset && a->palette_span == b->palette_span;
}

/* Keep the recent trajectory in a circular buffer. Only new samples
   require integration, even while the user moves the camera. */
int fractus_flow_draw_trail(fractus_framebuffer *fb, const fractus_attractor_3d_params *camera,
    fractus_flow_cache *cache, uint64_t now_ms)
{
    if (!cache->samples || !same_orbit(camera, &cache->source) ||
        !fractus_attractor_window_valid(&camera->window)) return 0;
    fractus_flow_trail *t = cache->trail;
    if (!t) {
        uint32_t base_length = (uint32_t)fmin(camera->iterations, fmax(1, round(8.0 / camera->dt)));
        uint32_t length = camera->kind == FRACTUS_FLOW_THOMAS ? 8u * base_length :
            (camera->kind == FRACTUS_FLOW_SPROTT_F || camera->kind == FRACTUS_FLOW_ROSSLER || camera->kind == FRACTUS_FLOW_CHUA ||
            camera->kind == FRACTUS_FLOW_DUFFING) ? 4u * base_length : base_length;
        t = calloc(1, sizeof(*t) + (length + 1u) * sizeof(*t->points));
        if (!t) return 0;
        t->length = length;
        t->last_ms = now_ms;
        t->state = (orbit_xyz){cache->initial_state[0], cache->initial_state[1], cache->initial_state[2]};
        t->points[0] = cache->samples[0];
        cache->trail = t;
    }
    uint32_t capacity = t->length + 1;
    double elapsed = now_ms >= t->last_ms ? fmin(now_ms - t->last_ms, 100) : 0;
    t->last_ms = now_ms;
    const double units_per_second = camera->kind == FRACTUS_FLOW_THOMAS ? 8.0 :
        (camera->kind == FRACTUS_FLOW_SPROTT_F || camera->kind == FRACTUS_FLOW_ROSSLER || camera->kind == FRACTUS_FLOW_CHUA ||
            camera->kind == FRACTUS_FLOW_DUFFING) ? 4.0 : 2.0;
    t->remainder += elapsed * units_per_second / 1000.0;
    while (t->remainder >= camera->dt) {
        orbit_xyz point = next_position(&t->state, camera);
        fractus_flow_sample next = {point.x, point.y, point.z, 0};
        if (!isfinite(next.x) || !isfinite(next.y) || !isfinite(next.z)) return 0;
        if (t->used < t->length) ++t->used;
        else t->first = (t->first + 1) % capacity;
        t->points[(t->first + t->used) % capacity] = next;
        t->remainder -= camera->dt;
    }

    /* Fade the current palette into its background and highlight the tips. */
    fractus_color_rgba8 bg = fb->palette.entries[0];
    int tip = (bg.r + 2 * bg.g + bg.b < 512) ? 255 : 0;
    for (unsigned i = 1; i < 256; ++i) {
        fractus_color_rgba8 *c = &fb->palette.entries[i];
        double age = i / 255.0;
        double highlight = 0.35 + 0.65 * pow(age, 12);
        double base = 1 - age, hue = age * (1 - highlight), light = age * highlight * tip;
        c->r = (uint8_t)round(base * bg.r + hue * c->r + light);
        c->g = (uint8_t)round(base * bg.g + hue * c->g + light);
        c->b = (uint8_t)round(base * bg.b + hue * c->b + light);
    }
    fb->palette_dirty = 1;
    memset(fb->index_pixels, 0, (size_t)fb->size.height * fb->pitch_pixels);
    projected_point p = {0};
    for (uint32_t i = 0; i <= t->used; ++i) {
        const fractus_flow_sample *s = &t->points[(t->first + i) % capacity];
        projected_point previous = p;
        p = flow_project(camera, s->x, s->y, s->z, cache->z_center);
        if (i) {
            uint32_t age = t->used - i;
            uint8_t color = (uint8_t)(255 - 254 * age / t->length);
            flow_segment(fb, &camera->window, previous, p, color);
        }
    }
    const fractus_attractor_window *v = &camera->window;
    int radius = (int)fmax(2, round(fmin(fb->size.width, fb->size.height) / 320.0));
    if (p.x >= v->xmin && p.x <= v->xmax && p.y >= v->ymin && p.y <= v->ymax) {
        int cx = (int)window_pixel(p.x, v->xmin, v->xmax, fb->size.width - 1);
        int cy = (int)window_pixel(p.y, v->ymax, v->ymin, fb->size.height - 1);
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (dx * dx + dy * dy <= radius * radius &&
                    (unsigned)(cx + dx) < fb->size.width && (unsigned)(cy + dy) < fb->size.height) {
                    fb->index_pixels[(size_t)(cy + dy) * fb->pitch_pixels + (cx + dx)] = 255;
                }
            }
        }
    }
    fb->pixels_dirty = 1;
    return 1;
}

static void redraw_orbit(fractus_framebuffer *fb, const fractus_attractor_3d_params *params,
    const fractus_flow_cache *cache)
{
    /* Project the basis once per view, including the offset of planar views. */
    double center = cache->z_center;
    projected_point origin = flow_project(params, 0, 0, center, center);
    projected_point u = flow_project(params, 1, 0, 0, 0);
    projected_point v = flow_project(params, 0, 1, 0, 0);
    projected_point w = flow_project(params, 0, 0, 1, 0);
    projected_point previous[2] = {0};
    memset(fb->index_pixels, 0, (size_t)fb->size.height * fb->pitch_pixels);
    for (size_t i = 0; i <= params->iterations; ++i) {
        const fractus_flow_sample *s = &cache->samples[i];
        double dx = s->x * u.x + s->y * v.x;
        double dy = s->x * u.y + s->y * v.y;
        double x = origin.x + (s->z - center) * w.x;
        double y = origin.y + (s->z - center) * w.y;
        projected_point pair[2] = {{x + dx, y + dy}, {x - dx, y - dy}};
        for (int j = 0; j < (params->kind != FRACTUS_FLOW_LORENZ ? 1 : 2); ++j) {
            if (i) flow_segment(fb, &params->window, previous[j], pair[j], s->color);
            previous[j] = pair[j];
        }
    }
    fb->pixels_dirty = 1;
}

fractus_status fractus_fractal_render_flow_view(
    fractus_framebuffer *framebuffer, const fractus_attractor_3d_params *params,
    fractus_attractor_window *visible)
{
    return fractus_flow_render_cached(framebuffer, params, visible, NULL);
}

fractus_status fractus_flow_render_cached(
    fractus_framebuffer *framebuffer, const fractus_attractor_3d_params *params,
    fractus_attractor_window *visible, fractus_flow_cache *cache)
{
    int32_t width;
    int32_t height;
    int32_t pitch;
    uint32_t i;
    double x = 0.1;
    double y = 0.0;
    double z = 0.0;
    double x_min_s = 1e9, x_max_s = -1e9;
    double y_min_s = 1e9, y_max_s = -1e9;
    double z_min_s = 1e9, z_max_s = -1e9;
    double x_max_abs, y_max_abs;
    double z_center, z_span;
    double x_span, y_span;
    double h_span, v_span, v_center;
    double scale_h, scale_v, scale;
    fractus_attractor_window window;
    double c_focus, c_z, d_max;
    uint16_t pal_offset;
    uint16_t pal_span;
    const uint32_t sample_steps = (params != NULL && params->iterations > 20000u) ? 20000u : (params != NULL ? params->iterations : 10000u);

    if (framebuffer == NULL || !framebuffer->initialized || params == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    width = (int32_t)framebuffer->size.width;
    height = (int32_t)framebuffer->size.height;
    pitch = (int32_t)framebuffer->pitch_pixels;
    pal_offset = params->palette_offset;
    pal_span = (params->palette_span >= 2u) ? params->palette_span : FRACTUS_PALETTE_SPAN;

    if (width <= 0 || height <= 0 || params->iterations == 0u || !isfinite(params->dt) || params->dt <= 0.0) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (cache && cache->samples && params->window.enabled &&
        same_orbit(&cache->source, params)) {
        if (!fractus_attractor_window_valid(&params->window)) return FRACTUS_STATUS_INVALID_ARGUMENT;
        if (visible) *visible = params->window;
        redraw_orbit(framebuffer, params, cache);
        return FRACTUS_STATUS_OK;
    }

    /* The usual seed lies on the invariant x-axis of the Dadras system. */
    if (params->kind == FRACTUS_FLOW_DADRAS) {
        x = 5;
        z = -4;
    }
    orbit_xyz seed = {x, y, z};
    if (params->kind == FRACTUS_FLOW_DUFFING) {
        if (!isfinite(params->e) || params->e < 0 || params->e > 360 ||
            !(params->sigma >= 0 && params->sigma <= 1) ||
            !(params->rho >= 0 && params->rho <= 2) ||
            !(params->d >= -2 && params->d <= 2) ||
            !(params->beta >= 0.5 && params->beta <= 2)) return FRACTUS_STATUS_INVALID_ARGUMENT;
        seed = duffing_initial_state(params);
        orbit_xyz start = flow_position(seed, params);
        x = start.x;
        y = start.y;
        z = start.z;
    } else {
        uint32_t warmup = params->kind != FRACTUS_FLOW_LORENZ ? (uint32_t)fmin(100000, ceil(100.0 / params->dt)) : 2000u;
        for (i = 0u; i < warmup; ++i) orbit_step(&x, &y, &z, params);
        seed = (orbit_xyz){x, y, z};
    }

    /* 2. Muestreo para determinar limites reales con simetria horizontal estricta */
    {
        orbit_xyz sample = seed;
        for (i = 0u; i < sample_steps; ++i) {
            orbit_xyz point = next_position(&sample, params);
            double sx = point.x, sy = point.y, sz = point.z;
            if (!isfinite(sx) || !isfinite(sy) || !isfinite(sz)) return FRACTUS_STATUS_INVALID_ARGUMENT;
            if (sx < x_min_s) x_min_s = sx;
            if (sx > x_max_s) x_max_s = sx;
            if (sy < y_min_s) y_min_s = sy;
            if (sy > y_max_s) y_max_s = sy;
            if (sz < z_min_s) z_min_s = sz;
            if (sz > z_max_s) z_max_s = sz;
        }

        if (x_max_s - x_min_s < 1e-4 || z_max_s - z_min_s < 1e-4) {
            x_min_s = -25.0;
            x_max_s = 25.0;
            y_min_s = -25.0;
            y_max_s = 25.0;
            z_min_s = 0.0;
            z_max_s = 55.0;
        }
    }

    /* Margen de seguridad del 15% */
    x_max_abs = (fabs(x_min_s) > fabs(x_max_s) ? fabs(x_min_s) : fabs(x_max_s)) * 1.15;
    y_max_abs = (fabs(y_min_s) > fabs(y_max_s) ? fabs(y_min_s) : fabs(y_max_s)) * 1.15;
    z_center = (z_min_s + z_max_s) * 0.5;
    z_span = (z_max_s - z_min_s) * 1.15;
    x_span = 2.0 * x_max_abs;
    y_span = 2.0 * y_max_abs;

    /* Seleccionar dimensiones segun la proyeccion planar configurada */
    if (params->projection == FRACTUS_FLOW_PROJECTION_XY) {
        h_span = x_span;
        v_span = y_span;
        v_center = 0.0;
    } else if (params->projection == FRACTUS_FLOW_PROJECTION_YZ) {
        h_span = y_span;
        v_span = z_span;
        v_center = z_center;
    } else if (params->projection == FRACTUS_FLOW_PROJECTION_CUSTOM) {
        double u_min_s = 1e9, u_max_s = -1e9;
        double v_min_s = 1e9, v_max_s = -1e9;
        orbit_xyz sample = seed;

        for (i = 0u; i < sample_steps; ++i) {
            double u1, v1, u2, v2;
            orbit_xyz point = next_position(&sample, params);
            double sx = point.x, sy = point.y, sz = point.z;
            fractus_flow_project_point_3d(sx, sy, sz - z_center, params->rot_x, params->rot_y, params->rot_z, &u1, &v1);
            if (params->kind != FRACTUS_FLOW_LORENZ) {
                u2 = u1;
                v2 = v1;
            } else {
                fractus_flow_project_point_3d(-sx, -sy, sz - z_center, params->rot_x, params->rot_y, params->rot_z, &u2, &v2);
            }
            if (u1 < u_min_s) u_min_s = u1;
            if (u1 > u_max_s) u_max_s = u1;
            if (u2 < u_min_s) u_min_s = u2;
            if (u2 > u_max_s) u_max_s = u2;
            if (v1 < v_min_s) v_min_s = v1;
            if (v1 > v_max_s) v_max_s = v1;
            if (v2 < v_min_s) v_min_s = v2;
            if (v2 > v_max_s) v_max_s = v2;
        }

        {
            double u_max_abs = (fabs(u_min_s) > fabs(u_max_s) ? fabs(u_min_s) : fabs(u_max_s)) * 1.15;
            h_span = 2.0 * u_max_abs;
            v_span = (v_max_s - v_min_s) * 1.15;
            v_center = (v_min_s + v_max_s) * 0.5;
            if (h_span < 1e-4) h_span = 50.0;
            if (v_span < 1e-4) v_span = 50.0;
        }
    } else { /* FRACTUS_FLOW_PROJECTION_XZ */
        h_span = x_span;
        v_span = z_span;
        v_center = z_center;
    }

    /* Escala 1:1 preservando aspecto geometrico real */
    scale_h = ((double)width - 24.0) / h_span;
    scale_v = ((double)height - 36.0) / v_span;
    scale = (scale_h < scale_v) ? scale_h : scale_v;

    window = params->window;
    if (!window.enabled) {
        if (!isfinite(scale) || scale <= 0) scale = 1.0;
        double rx = fmax(width - 1, 1) / (2 * scale);
        double ry = fmax(height - 1, 1) / (2 * scale);
        window = (fractus_attractor_window){1, -rx, rx, v_center - ry, v_center + ry};
    }
    if (!fractus_attractor_window_valid(&window)) return FRACTUS_STATUS_INVALID_ARGUMENT;
    if (visible) *visible = window;

    if (cache) {
        fractus_flow_cache_clear(cache);
        cache->z_center = z_center;
        cache->initial_state[0] = seed.x;
        cache->initial_state[1] = seed.y;
        cache->initial_state[2] = seed.z;
        if (params->iterations <= 99999u) {
            cache->samples = malloc(((size_t)params->iterations + 1) * sizeof(*cache->samples));
            if (cache->samples) cache->samples[0] = (fractus_flow_sample){x, y, z, 0};
        }
    }

    /* Focos fijos del atractor de Lorenz para calculo del gradiente de color */
    c_focus = (params->rho > 1.0) ? sqrt(params->beta * (params->rho - 1.0)) : 0.0;
    c_z = (params->rho > 1.0) ? (params->rho - 1.0) : 0.0;
    d_max = (c_focus > 0.0) ? (c_focus * 3.5) : 30.0;
    if (d_max < 1.0) {
        d_max = 1.0;
    }

    /* Limpiar framebuffer antes de dibujar */
    (void)memset(framebuffer->index_pixels, 0, (size_t)height * (size_t)pitch);

    /* 3. Trazado continuo con segmentos de linea (Bresenham) y doble orbita simetrica */
    {
        projected_point previous[2] = {
            flow_project(params, x, y, z, z_center),
            flow_project(params, -x, -y, z, z_center)
        };
        for (i = 0u; i < params->iterations; ++i) {
            double norm;
            uint32_t cidx;
            uint8_t color_val;

            orbit_xyz pos = next_position(&seed, params);
            x = pos.x;
            y = pos.y;
            z = pos.z;

            if (!isfinite(x) || !isfinite(y) || !isfinite(z)) return FRACTUS_STATUS_INVALID_ARGUMENT;

            if (params->kind != FRACTUS_FLOW_LORENZ) {
                /* Bring out height differences near the flat part of the spiral. */
                norm = 1.0 - sqrt(fmax(0, (z - z_min_s) / (z_max_s - z_min_s)));
            } else {
                double d1 = sqrt((x - c_focus) * (x - c_focus) + (y - c_focus) * (y - c_focus) + (z - c_z) * (z - c_z));
                double d2 = sqrt((x + c_focus) * (x + c_focus) + (y + c_focus) * (y + c_focus) + (z - c_z) * (z - c_z));
                norm = (d1 < d2 ? d1 : d2) / d_max;
            }
            if (norm > 1.0) norm = 1.0;
            if (norm < 0.0) norm = 0.0;

            /* Foco/nucleo -> indice maximo (calido/rojo); bucles exteriores -> indice menor (frio/azul) */
            cidx = (uint32_t)pal_offset + (uint32_t)((1.0 - norm) * (double)(pal_span - 1u));
            if (cidx >= FRACTUS_PALETTE_SIZE) {
                cidx = FRACTUS_PALETTE_SIZE - 1u;
            }
            if (params->kind != FRACTUS_FLOW_LORENZ && !cidx) cidx = 1;
            color_val = (uint8_t)cidx;
            if (cache && cache->samples) {
                cache->samples[i + 1] = (fractus_flow_sample){x, y, z, color_val};
            }

            for (int orbit = 0; orbit < (params->kind != FRACTUS_FLOW_LORENZ ? 1 : 2); ++orbit) {
                projected_point point = flow_project(params, orbit ? -x : x, orbit ? -y : y, z, z_center);
                flow_segment(framebuffer, &window, previous[orbit], point, color_val);
                previous[orbit] = point;
            }
        }
    }

    if (cache) cache->source = *params;
    framebuffer->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

typedef struct map_point {
    double x, y;
} map_point;

typedef struct map_bounds {
    map_point start, min, max;
} map_bounds;

static double gumowski_g(double x, double mu)
{
    double square = x * x;
    return mu * x + 2.0 * (1.0 - mu) * square / (1.0 + square);
}

static double duffing_acceleration(double x, double v, double drive, const fractus_attractor_2d_params *p)
{
    return x * (p->d - x * x) - p->a * v + drive;
}

enum { DUFFING_STEPS = 64 };
#define DUFFING_DEGREES (360.0 / DUFFING_STEPS)

/* Integrate from a known drive phase. The stroboscopic orbit always advances
   by complete periods, independently of the phase chosen for observation. */
static map_point duffing_advance(map_point point, const fractus_attractor_2d_params *p,
    double start_deg, double span_deg, int steps, map_bounds *extent)
{
    if (!steps) return point;
    const double radians = 3.14159265358979323846 / 180;
    const double start = start_deg * radians;
    const double half_phase = 0.5 * span_deg * radians / steps;
    const double h = 2.0 * half_phase / p->c;
    const double factor = 2.0 * cos(half_phase);
    double drive = p->b * cos(start), mid = p->b * cos(start + half_phase);
    double x = point.x, v = point.y;
    for (int i = 0; i < steps; ++i) {
        /* cos(t+h) = 2 cos(h) cos(t) - cos(t-h), at half steps. */
        double end = factor * mid - drive;
        double a1 = duffing_acceleration(x, v, drive, p);
        double v2 = v + 0.5 * h * a1;
        double a2 = duffing_acceleration(x + 0.5 * h * v, v2, mid, p);
        double v3 = v + 0.5 * h * a2;
        double a3 = duffing_acceleration(x + 0.5 * h * v2, v3, mid, p);
        double v4 = v + h * a3;
        double a4 = duffing_acceleration(x + h * v3, v4, end, p);
        x += (h / 6) * (v + 2 * (v2 + v3) + v4);
        v += (h / 6) * (a1 + 2 * (a2 + a3) + a4);
        if (extent) {
            if (x < extent->min.x) extent->min.x = x;
            if (x > extent->max.x) extent->max.x = x;
            if (v < extent->min.y) extent->min.y = v;
            if (v > extent->max.y) extent->max.y = v;
        }
        mid = factor * end - mid;
        drive = end;
    }
    return (map_point){x, v};
}

static map_point map_step(map_point p, const fractus_attractor_2d_params *params)
{
    if (params->kind == FRACTUS_MAP_DUFFING) return duffing_advance(p, params, 0, 360, DUFFING_STEPS, NULL);
    if (params->kind == FRACTUS_MAP_TINKERBELL) {
        return (map_point){
            p.x * p.x - p.y * p.y + params->a * p.x + params->b * p.y,
            2.0 * p.x * p.y + params->c * p.x + params->d * p.y
        };
    }
    if (params->kind == FRACTUS_MAP_LOZI) {
        return (map_point){1.0 - params->a * fabs(p.x) + p.y, params->b * p.x};
    }
    if (params->kind == FRACTUS_MAP_FIELD_GOLUBITSKY) {
        /* u + iv = z^(n-1). The last term uses its complex conjugate. */
        double x = p.x, y = p.y, u = x, v = y;
        for (int i = 2; i < params->symmetry; ++i) {
            double real = u * x - v * y;
            v = u * y + v * x;
            u = real;
        }
        double scale = params->a + params->b * (x * x + y * y) + params->c * (u * x - v * y);
        return (map_point){scale * x - params->omega * y + params->d * u,
                           scale * y + params->omega * x - params->d * v};
    }
    if (params->kind == FRACTUS_MAP_SVENSSON) {
        double ax = params->a * p.x, by = params->b * p.y;
        return (map_point){params->d * sin(ax) - sin(by), params->c * cos(ax) + cos(by)};
    }
    if (params->kind == FRACTUS_MAP_PICKOVER) {
        return (map_point){sin(params->a * p.y) + params->c * cos(params->a * p.x),
                           sin(params->b * p.x) + params->d * cos(params->b * p.y)};
    }
    if (params->kind == FRACTUS_MAP_PETER_DE_JONG) {
        return (map_point){sin(params->a * p.y) - cos(params->b * p.x),
                           sin(params->c * p.x) - cos(params->d * p.y)};
    }
    if (params->kind == FRACTUS_MAP_GUMOWSKI_MIRA) {
        double x = p.y + params->a * p.y * (1.0 - params->b * p.y * p.y) + gumowski_g(p.x, params->mu);
        return (map_point){x, gumowski_g(x, params->mu) - p.x};
    }
    if (params->kind == FRACTUS_MAP_IKEDA) {
        double angle = params->b - 6.0 / (1.0 + p.x * p.x + p.y * p.y);
        double c = cos(angle), s = sin(angle);
        return (map_point){1.0 + params->a * (p.x * c - p.y * s),
                             params->a * (p.x * s + p.y * c)};
    }
    return (map_point){1.0 - params->a * p.x * p.x + p.y, params->b * p.x};
}

static map_point duffing_at_phase(map_point p, const fractus_attractor_2d_params *params)
{
    double phase = fmod(params->phase_deg, 360.0);
    double fraction = fmod(phase, DUFFING_DEGREES);
    if (fraction > 0) p = duffing_advance(p, params, 0, fraction, 1, NULL);
    return duffing_advance(p, params, fraction, phase - fraction, (int)(phase / DUFFING_DEGREES), NULL);
}

static fractus_attractor_2d_params duffing_coefficients(const fractus_attractor_3d_params *params)
{
    return (fractus_attractor_2d_params){.kind = FRACTUS_MAP_DUFFING,
        .a = params->sigma, .b = params->rho, .c = params->beta, .d = params->d,
        .phase_deg = params->e};
}

static orbit_xyz duffing_initial_state(const fractus_attractor_3d_params *params)
{
    fractus_attractor_2d_params p = duffing_coefficients(params);
    map_point point = {0, 0};
    for (int i = 0; i < 500; ++i) point = map_step(point, &p);
    point = duffing_at_phase(point, &p);
    return (orbit_xyz){point.x, point.y, fmod(p.phase_deg, 360)};
}

static void duffing_step(orbit_xyz *state, const fractus_attractor_3d_params *params)
{
    fractus_attractor_2d_params p = duffing_coefficients(params);
    double span = params->dt * p.c * (180 / 3.14159265358979323846);
    map_point point = duffing_advance((map_point){state->x, state->y}, &p, state->z, span, 1, NULL);
    *state = (orbit_xyz){point.x, point.y, fmod(state->z + span, 360)};
}

static int continuous_curve(const fractus_attractor_2d_params *params)
{
    return params->kind == FRACTUS_MAP_DUFFING && params->continuous;
}

static map_point next_sample(map_point *orbit, const fractus_attractor_2d_params *params,
    uint64_t index)
{
    if (continuous_curve(params)) {
        double phase = fmod(params->phase_deg + (index % DUFFING_STEPS) * DUFFING_DEGREES, 360.0);
        *orbit = duffing_advance(*orbit, params, phase, DUFFING_DEGREES, 1, NULL);
        return *orbit;
    }
    *orbit = map_step(*orbit, params);
    return params->kind == FRACTUS_MAP_DUFFING ? duffing_at_phase(*orbit, params) : *orbit;
}

struct fractus_duffing_cache {
    fractus_attractor_2d_params source;
    uint32_t *visits;
    size_t *touched;
    size_t capacity;
    map_point points[]; /* Phase zero followed by the current section. */
};

void fractus_duffing_cache_clear(fractus_duffing_cache **cache)
{
    if (*cache) {
        free((*cache)->visits);
        free((*cache)->touched);
        free(*cache);
        *cache = NULL;
    }
}

/* Discrete maps jump between points. Keep the last four seconds without
   joining consecutive samples or recomputing the full static drawing. */
enum { MAP_POINTS_PER_SECOND = 1200, MAP_TRAIL_SIZE = 4 * MAP_POINTS_PER_SECOND };

struct fractus_map_trail {
    uint64_t last_ms;
    unsigned fraction, count, head;
    map_point orbit;
    uint64_t sample_index;
    map_point points[MAP_TRAIL_SIZE];
    size_t bytes;
    uint8_t pixels[]; /* Original indices followed by the dim background. */
};

void fractus_map_stop_trail(fractus_framebuffer *fb, fractus_map_trail **trail)
{
    fractus_map_trail *t = *trail;
    if (!t) return;
    if (fb && fb->index_pixels && t->bytes == (size_t)fb->pitch_pixels * fb->size.height) {
        memcpy(fb->index_pixels, t->pixels, t->bytes);
        fb->pixels_dirty = 1;
    }
    free(t);
    *trail = NULL;
}

static void map_trail_palette(fractus_framebuffer *fb)
{
    fractus_palette source = fb->palette;
    fractus_color_rgba8 bg = source.entries[0];
    int light = bg.r + 2 * bg.g + bg.b < 512 ? 255 : 0;
    for (unsigned i = 1; i < 256; ++i) {
        /* Reserve 1..63 for the static map and 64..255 for point age. */
        int base = i < 64;
        double level = base ? 0.22 : (i - 63) / 192.0;
        double highlight = base ? 0.18 : 0.45 + 0.55 * level * level;
        fractus_color_rgba8 c = source.entries[base ? i * 4 : 1 + (i - 64) * 254 / 191];
        double hue = level * (1 - highlight), glow = light * level * highlight;
        fb->palette.entries[i] = (fractus_color_rgba8){
            (uint8_t)round(bg.r * (1 - level) + hue * c.r + glow),
            (uint8_t)round(bg.g * (1 - level) + hue * c.g + glow),
            (uint8_t)round(bg.b * (1 - level) + hue * c.b + glow), 255};
    }
    fb->palette_dirty = 1;
}

int fractus_map_draw_trail(fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    fractus_map_trail **trail, uint64_t now_ms, int new_background)
{
    const fractus_attractor_window *v = &params->window;
    if (!fractus_attractor_window_valid(v)) return 0;
    size_t bytes = (size_t)fb->pitch_pixels * fb->size.height;
    fractus_map_trail *t = *trail;
    if (t && t->bytes != bytes) {
        fractus_map_stop_trail(NULL, trail);
        t = NULL;
    }
    if (!t) {
        if (bytes > (SIZE_MAX - sizeof(*t)) / 2) return 0;
        t = calloc(1, sizeof(*t) + 2 * bytes);
        if (!t) return 0;
        *trail = t;
        t->bytes = bytes;
        map_point p = {params->x0, params->y0};
        for (uint32_t i = 0; i < params->burn_in; ++i) p = map_step(p, params);
        t->orbit = continuous_curve(params) ? duffing_at_phase(p, params) : p;
        t->points[0] = next_sample(&t->orbit, params, t->sample_index++);
        t->count = 1;
        new_background = 1;
    }
    if (new_background) {
        memcpy(t->pixels, fb->index_pixels, bytes);
        for (size_t i = 0; i < bytes; ++i) {
            unsigned c = t->pixels[i];
            t->pixels[bytes + i] = c ? 1 + (c - 1) * 62 / 254 : 0;
        }
        t->last_ms = now_ms;
    }
    unsigned elapsed = now_ms > t->last_ms ? (unsigned)fmin(100, now_ms - t->last_ms) : 0;
    t->last_ms = now_ms;
    unsigned rate = continuous_curve(params) ? 2 * DUFFING_STEPS : MAP_POINTS_PER_SECOND;
    unsigned trail_length = 4 * rate;
    t->fraction += elapsed * rate;
    while (t->fraction >= 1000) {
        map_point next = next_sample(&t->orbit, params, t->sample_index++);
        if (!isfinite(next.x) || !isfinite(next.y)) return 0;
        t->head = (t->head + 1) % MAP_TRAIL_SIZE;
        t->points[t->head] = next;
        if (t->count < trail_length) ++t->count;
        t->fraction -= 1000;
    }
    map_trail_palette(fb);
    memcpy(fb->index_pixels, t->pixels + bytes, bytes);
    int radius = (int)(fmin(fb->size.width, fb->size.height) / 850);
    for (unsigned age = t->count; age-- > 0;) {
        map_point p = t->points[(t->head + MAP_TRAIL_SIZE - age) % MAP_TRAIL_SIZE];
        if (continuous_curve(params) && age + 1 < t->count) {
            map_point prev = t->points[(t->head + MAP_TRAIL_SIZE - age - 1) % MAP_TRAIL_SIZE];
            flow_segment(fb, v, (projected_point){prev.x, prev.y}, (projected_point){p.x, p.y},
                (uint8_t)(255 - age * 191 / (trail_length - 1)));
        }
        if (p.x < v->xmin || p.x > v->xmax || p.y < v->ymin || p.y > v->ymax) continue;
        int x = (int)window_pixel(p.x, v->xmin, v->xmax, fb->size.width - 1);
        int y = (int)window_pixel(p.y, v->ymax, v->ymin, fb->size.height - 1);
        int r = age == 0 ? radius + 2 : radius;
        uint8_t color = (uint8_t)(255 - age * 191 / (trail_length - 1));
        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                if (dx * dx + dy * dy <= r * r && (unsigned)(x + dx) < fb->size.width &&
                    (unsigned)(y + dy) < fb->size.height)
                    fb->index_pixels[(size_t)(y + dy) * fb->pitch_pixels + (x + dx)] = color;
            }
        }
    }
    fb->pixels_dirty = 1;
    return 1;
}

/* Both passes report in blocks so the progress API can keep 32-bit counters. */
/* Duffing integrates 64 RK4 steps per point. Poll input more often. */
static uint32_t map_block_size(fractus_map_kind kind)
{
    return kind == FRACTUS_MAP_DUFFING ? 1024u : 65536u;
}

static int map_cancelled(const fractus_render_progress *progress, uint64_t done, uint64_t total, uint32_t block)
{
    return fractus_render_progress_report(progress, (uint32_t)(done / block),
        (uint32_t)((2 * total + block - 1) / block));
}

int fractus_attractor_window_valid(const fractus_attractor_window *window)
{
    return window && window->xmax > window->xmin && window->ymax > window->ymin &&
        isfinite(window->xmax - window->xmin) && isfinite(window->ymax - window->ymin);
}

static fractus_status map_measure(const fractus_attractor_2d_params *params, map_bounds *bounds,
    fractus_duffing_cache *cache,
    const fractus_render_progress *progress)
{
    if (!params || (params->window.enabled && !fractus_attractor_window_valid(&params->window)) ||
        !isfinite(params->a) || !isfinite(params->b) ||
        (params->kind != FRACTUS_MAP_HENON && params->kind != FRACTUS_MAP_LOZI && params->kind != FRACTUS_MAP_IKEDA &&
            params->kind != FRACTUS_MAP_GUMOWSKI_MIRA && !fractus_map_has_at_least_four_coefficients(params->kind)) ||
        (fractus_map_has_at_least_four_coefficients(params->kind) &&
            (!isfinite(params->c) || !isfinite(params->d))) ||
        (params->kind == FRACTUS_MAP_FIELD_GOLUBITSKY &&
            (params->symmetry < FRACTUS_ICON_MIN_ORDER || params->symmetry > FRACTUS_ICON_MAX_ORDER ||
             !isfinite(params->omega) || fabs(params->omega) > 20 || fabs(params->a) > 20 ||
             fabs(params->b) > 20 || fabs(params->c) > 20 || fabs(params->d) > 20)) ||
        (params->kind == FRACTUS_MAP_GUMOWSKI_MIRA && !isfinite(params->mu)) ||
        (params->kind == FRACTUS_MAP_DUFFING && (!isfinite(params->phase_deg) || params->phase_deg < 0 ||
            params->phase_deg > 360 || (params->continuous != 0 && params->continuous != 1) || params->a < 0 || params->a > 1 ||
            params->b < 0 || params->b > 2 || params->c < 0.5 || params->c > 2 ||
            params->d < -2 || params->d > 2)) ||
        (params->kind == FRACTUS_MAP_IKEDA && (params->a < 0 || params->a > 1)) ||
        !isfinite(params->x0) || !isfinite(params->y0) ||
        !params->iterations || params->iterations > FRACTUS_MAP_MAX_STEPS ||
        params->burn_in > FRACTUS_MAP_MAX_BURN_IN || !params->palette_span ||
        params->palette_offset + params->palette_span > 256 ||
        params->palette_offset + params->palette_span <= 1) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    map_point p = {params->x0, params->y0};
    const uint32_t block = map_block_size(params->kind);
    for (uint64_t i = 0; i < params->burn_in + params->iterations; ++i) {
        if (i >= params->burn_in && (i - params->burn_in) % block == 0 &&
            map_cancelled(progress, i - params->burn_in, params->iterations, block)) {
            return FRACTUS_STATUS_CANCELLED;
        }
        if (i == params->burn_in) {
            if (continuous_curve(params)) p = duffing_at_phase(p, params);
            bounds->start = p;
        }
        if (i < params->burn_in) {
            p = map_step(p, params);
        } else {
            uint64_t index = i - params->burn_in;
            map_point sample;
            if (params->kind == FRACTUS_MAP_DUFFING && !params->continuous && !params->window.enabled) {
                /* A fixed window spanning the entire cycle avoids cropping later phases. */
                if (!index) bounds->min = bounds->max = p;
                p = duffing_advance(p, params, 0, 360, DUFFING_STEPS, bounds);
                sample = duffing_at_phase(p, params);
            } else {
                sample = next_sample(&p, params, index);
                if (!index) bounds->min = bounds->max = continuous_curve(params) ? bounds->start : sample;
            }
            if (cache) {
                cache->points[index] = p;
                cache->points[params->iterations + index] = sample;
            }
            if (!isfinite(sample.x) || !isfinite(sample.y)) return FRACTUS_STATUS_INVALID_ARGUMENT;
            if (sample.x < bounds->min.x) bounds->min.x = sample.x;
            if (sample.x > bounds->max.x) bounds->max.x = sample.x;
            if (sample.y < bounds->min.y) bounds->min.y = sample.y;
            if (sample.y > bounds->max.y) bounds->max.y = sample.y;
        }
        if (!isfinite(p.x) || !isfinite(p.y) || fabs(p.x) > 1e100 || fabs(p.y) > 1e100) {
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        }
    }
    return FRACTUS_STATUS_OK;
}

int fractus_map_valid(const fractus_attractor_2d_params *params)
{
    /* Keep form submission and loading metadata bounded even for 10^12 points. */
    if (!params || params->iterations > FRACTUS_MAP_MAX_STEPS) return 0;
    fractus_attractor_2d_params sample = *params;
    uint32_t block = map_block_size(params->kind);
    if (sample.iterations > block) sample.iterations = block;
    map_bounds bounds;
    return map_measure(&sample, &bounds, NULL, NULL) == FRACTUS_STATUS_OK;
}

fractus_status fractus_fractal_render_map(
    fractus_framebuffer *fb, const fractus_attractor_2d_params *params)
{
    return fractus_fractal_render_map_progress(fb, params, NULL, NULL);
}

static fractus_status render_map(fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible,
    fractus_duffing_cache *cache, int reuse)
{
    map_bounds bounds = {0};
    if (!fb || !fb->initialized || !fb->index_pixels || !fb->size.width || !fb->size.height ||
        fb->pitch_pixels < fb->size.width) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (!reuse) {
        fractus_status status = map_measure(params, &bounds, cache, progress);
        if (status != FRACTUS_STATUS_OK) return status;
    }

    const double w = fb->size.width - 1u, h = fb->size.height - 1u;
    const double dx = bounds.max.x - bounds.min.x, dy = bounds.max.y - bounds.min.y;
    const double cx = bounds.min.x + dx * 0.5, cy = bounds.min.y + dy * 0.5;
    const double sx = dx > 0 ? w / dx : HUGE_VAL;
    const double sy = dy > 0 ? h / dy : HUGE_VAL;
    fractus_attractor_window window = params->window;
    if (!window.enabled) {
        double scale = 0.9 * fmin(sx, sy);
        if (!isfinite(scale) || scale <= 0) scale = fmax(w, h) * 0.5;
        if (scale <= 0) scale = 1;
        double rx = fmax(w, 1) / (2 * scale);
        double ry = fmax(h, 1) / (2 * scale);
        if (!(cx - rx < cx + rx)) rx = fmax(1.0, fabs(cx) * 1e-12);
        if (!(cy - ry < cy + ry)) ry = fmax(1.0, fabs(cy) * 1e-12);
        window = (fractus_attractor_window){1, cx - rx, cx + rx, cy - ry, cy + ry};
    }
    const unsigned first = params->palette_offset ? params->palette_offset : 1u;
    const unsigned last = params->palette_offset + params->palette_span - 1u;
    const uint32_t block = map_block_size(params->kind);
    map_point orbit = bounds.start;
    map_point *section = cache ? cache->points + params->iterations : NULL;
    double previous_phase = cache ? cache->source.phase_deg : 0;
    /* Count visits independently of the palette and the framebuffer pitch. */
    uint64_t *visits = NULL, peak = 0;
    size_t touched = 0;
    if (cache) {
        /* Only the visited pixels need recolouring and clearing between phases. */
        size_t capacity = (size_t)fb->pitch_pixels * fb->size.height;
        if (capacity > cache->capacity) {
            free(cache->visits);
            cache->visits = calloc(capacity, sizeof(*cache->visits));
            cache->capacity = capacity;
        }
        if (!cache->touched) cache->touched = malloc((size_t)params->iterations * sizeof(*cache->touched));
        if (!cache->visits || !cache->touched) return FRACTUS_STATUS_ERROR;
    } else if (fractus_map_has_at_least_four_coefficients(params->kind) && !continuous_curve(params)) {
        visits = calloc((size_t)fb->size.width * fb->size.height, sizeof(*visits));
        if (!visits) return FRACTUS_STATUS_ERROR;
    }

    for (uint32_t row = 0; row < fb->size.height; ++row) {
        memset(fb->index_pixels + (size_t)row * fb->pitch_pixels, 0, fb->size.width);
    }
    for (uint64_t i = 0; i < params->iterations; ++i) {
        if (i % block == 0) {
            fb->pixels_dirty = 1;
            if (map_cancelled(progress, params->iterations + i, params->iterations, block)) {
                free(visits);
                return FRACTUS_STATUS_CANCELLED;
            }
        }
        map_point previous = orbit, p;
        if (section) {
            if (reuse && previous_phase != params->phase_deg) {
                if (params->phase_deg < 360 && params->phase_deg == previous_phase + DUFFING_DEGREES)
                    section[i] = duffing_advance(section[i], params, previous_phase, DUFFING_DEGREES, 1, NULL);
                else
                    section[i] = duffing_at_phase(cache->points[i], params);
            }
            p = section[i];
        } else {
            p = next_sample(&orbit, params, i);
        }
        if (continuous_curve(params)) {
            double phase = fmod(params->phase_deg + (i % DUFFING_STEPS) * DUFFING_DEGREES, 360.0);
            double shade = 0.5 + 0.5 * cos(phase * 3.14159265358979323846 / 180);
            flow_segment(fb, &window, (projected_point){previous.x, previous.y},
                (projected_point){p.x, p.y}, (uint8_t)(first + round(shade * (last - first))));
            continue;
        }
        if (p.x < window.xmin || p.x > window.xmax || p.y < window.ymin || p.y > window.ymax) {
            continue;
        }
        double x = window_pixel(p.x, window.xmin, window.xmax, w);
        double y = window_pixel(p.y, window.ymax, window.ymin, h);
        if (x >= 0 && x <= w && y >= 0 && y <= h) {
            if (cache) {
                size_t pixel = (size_t)y * fb->pitch_pixels + (size_t)x;
                uint32_t hits = ++cache->visits[pixel];
                if (hits == 1) cache->touched[touched++] = pixel;
                if (hits > peak) peak = hits;
                continue;
            }
            if (visits) {
                uint64_t hits = ++visits[(size_t)y * fb->size.width + (size_t)x];
                if (hits > peak) peak = hits;
                continue;
            }
            double t = dx > 0 ? (p.x - bounds.min.x) / dx : 0.5;
            fb->index_pixels[(size_t)y * fb->pitch_pixels + (size_t)x] =
                (uint8_t)(first + round(t * (last - first)));
        }
    }
    if (cache && touched) {
        double scale = (last - first) / log1p((double)peak);
        for (size_t i = 0; i < touched; ++i) {
            size_t pixel = cache->touched[i];
            fb->index_pixels[pixel] = (uint8_t)(first + round(log1p(cache->visits[pixel]) * scale));
            cache->visits[pixel] = 0;
        }
    }
    if (visits) {
        double scale = peak ? (last - first) / log1p((double)peak) : 0;
        for (uint32_t row = 0; row < fb->size.height; ++row) {
            for (uint32_t col = 0; col < fb->size.width; ++col) {
                uint64_t hits = visits[(size_t)row * fb->size.width + col];
                if (hits) fb->index_pixels[(size_t)row * fb->pitch_pixels + col] =
                    (uint8_t)(first + round(log1p((double)hits) * scale));
            }
        }
        free(visits);
    }
    if (visible) *visible = window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_fractal_render_map_progress(
    fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    return render_map(fb, params, progress, visible, NULL, 0);
}

fractus_status fractus_duffing_render(fractus_framebuffer *fb, const fractus_attractor_2d_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible, fractus_duffing_cache **cache)
{
    if (!params || !cache || params->kind != FRACTUS_MAP_DUFFING ||
        !isfinite(params->phase_deg) || params->phase_deg < 0 || params->phase_deg > 360)
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    if (*cache) {
        const fractus_attractor_2d_params *s = &(*cache)->source;
        if (params->continuous || !fractus_attractor_window_valid(&params->window) || !params->window.enabled ||
            params->iterations != s->iterations || params->burn_in != s->burn_in ||
            params->x0 != s->x0 || params->y0 != s->y0 || params->a != s->a ||
            params->b != s->b || params->c != s->c || params->d != s->d ||
            params->palette_span != s->palette_span || params->palette_offset != s->palette_offset)
            fractus_duffing_cache_clear(cache);
    }
    int reuse = *cache != NULL;
    /* Bound the two point buffers to 32 MiB. Larger drawings stream as usual. */
    if (!reuse && !params->continuous && params->iterations <= 1048576u) {
        *cache = calloc(1, sizeof(**cache) + 2 * (size_t)params->iterations * sizeof(map_point));
        if (*cache) (*cache)->source = *params;
    }
    fractus_status status = render_map(fb, params, progress, visible, *cache, reuse);
    if (status != FRACTUS_STATUS_OK) fractus_duffing_cache_clear(cache);
    else if (*cache) (*cache)->source = *params;
    return status;
}
