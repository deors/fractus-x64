#include "core/curves.h"
#include "core/plane.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct curve_point { double x, y; } curve_point;

typedef struct curve_canvas {
    fractus_framebuffer *fb;
    fractus_attractor_window window, clip;
    double sx, sy;
    int width, inset[FRACTUS_CURVE_MAX_WIDTH];
    const fractus_render_progress *progress;
    uint32_t done, side;
} curve_canvas;

/* Stamp a round pen. Even diameters are centred between pixels. */
static void stamp(const curve_canvas *c, int x, int y, uint8_t color)
{
    fractus_framebuffer *fb = c->fb;
    int left = x - c->width / 2;
    for (int i = 0; i < c->width; ++i) {
        int row = y - c->width / 2 + i;
        if ((unsigned)row >= fb->size.height) continue;
        int start = left + c->inset[i], end = left + c->width - c->inset[i];
        if (start < 0) start = 0;
        if (end > (int)fb->size.width) end = (int)fb->size.width;
        if (start < end)
            memset(fb->index_pixels + (size_t)row * fb->pitch_pixels + start, color, end - start);
    }
}

static void segment(const curve_canvas *c, curve_point a, curve_point b, uint8_t color)
{
    double from = 0, to = 1, dx = b.x - a.x, dy = b.y - a.y;
    if (!fractus_plane_clip_axis(a.x, dx, c->clip.xmin, c->clip.xmax, &from, &to) ||
        !fractus_plane_clip_axis(a.y, dy, c->clip.ymin, c->clip.ymax, &from, &to)) return;

    int x = (int)round((a.x + from * dx - c->window.xmin) * c->sx);
    int y = (int)round((c->window.ymax - (a.y + from * dy)) * c->sy);
    int x1 = (int)round((a.x + to * dx - c->window.xmin) * c->sx);
    int y1 = (int)round((c->window.ymax - (a.y + to * dy)) * c->sy);
    int w = abs(x1 - x), h = -abs(y1 - y), error = w + h;
    int step_x = x < x1 ? 1 : -1, step_y = y < y1 ? 1 : -1;
    for (;;) {
        stamp(c, x, y, color);
        if (x == x1 && y == y1) break;
        int twice = 2 * error;
        if (twice >= h) { error += h; x += step_x; }
        if (twice <= w) { error += w; y += step_y; }
    }
}

static int koch_edge(curve_canvas *c, curve_point a, curve_point b, int level)
{
    if (!level) {
        if (c->done % 8192 == 0 &&
            fractus_render_progress_report(c->progress, c->done, 3 * c->side)) return 0;
        /* Mirror the gradient on each side, independent of clipping and zoom. */
        uint32_t i = c->done++ % c->side;
        if (i >= c->side / 2) i = c->side - 1 - i;
        segment(c, a, b, (uint8_t)(255 - 224 * i / (c->side / 2 - 1)));
        return 1;
    }
    double dx = b.x - a.x, dy = b.y - a.y;
    if (level >= 3) {
        /* Successive bumps move at most sqrt(3)/6 * (1 + 1/3 + ...) edge lengths. */
        double margin = 0.5 * (fabs(dx) + fabs(dy));
        if (fmax(a.x,b.x) + margin < c->clip.xmin || fmin(a.x,b.x) - margin > c->clip.xmax ||
            fmax(a.y,b.y) + margin < c->clip.ymin || fmin(a.y,b.y) - margin > c->clip.ymax) {
            c->done += 1u << (2 * level);
            return 1;
        }
    }
    curve_point p = {a.x + dx / 3, a.y + dy / 3};
    curve_point q = {b.x - dx / 3, b.y - dy / 3};
    const double height = 0.28867513459481287; /* sqrt(3)/6 */
    curve_point tip = {a.x + dx / 2 + height * dy, a.y + dy / 2 - height * dx};
    return koch_edge(c, a, p, level - 1) && koch_edge(c, p, tip, level - 1) &&
           koch_edge(c, tip, q, level - 1) && koch_edge(c, q, b, level - 1);
}

fractus_status fractus_render_koch(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    if (!fb || !fb->initialized || !fb->index_pixels || fb->size.width < 2 || fb->size.height < 2 ||
        fb->pitch_pixels < fb->size.width || !params || params->level < 1 ||
        params->level > FRACTUS_KOCH_MAX_LEVEL || params->width < 1 || params->width > FRACTUS_CURVE_MAX_WIDTH)
        return FRACTUS_STATUS_INVALID_ARGUMENT;

    const double r = 0.86602540378443865; /* sqrt(3)/2 */
    const curve_point vertices[] = {{0,1}, {-r,-0.5}, {r,-0.5}, {0,1}};
    double w = fb->size.width - 1, h = fb->size.height - 1;
    fractus_attractor_window window = params->window;
    if (!window.enabled) {
        double scale = 0.9 * fmin(w / (2 * r), h / 2);
        double x = w / (2 * scale), y = h / (2 * scale);
        window = (fractus_attractor_window){1, -x, x, -y, y};
    }
    if (!fractus_attractor_window_valid(&window) || window.xmax - window.xmin < FRACTUS_PLANE_MIN_SPAN ||
        window.ymax - window.ymin < FRACTUS_PLANE_MIN_SPAN) return FRACTUS_STATUS_INVALID_ARGUMENT;
    curve_canvas c = {.fb = fb, .window = window, .progress = progress, .width = params->width,
        .side = 1u << (2 * params->level), .sx = w / (window.xmax - window.xmin),
        .sy = h / (window.ymax - window.ymin)};
    double mx = c.width / c.sx, my = c.width / c.sy;
    c.clip = (fractus_attractor_window){1, window.xmin - mx, window.xmax + mx, window.ymin - my, window.ymax + my};
    for (int i = 0; i < c.width; ++i) {
        int y = 2 * i + 1 - c.width;
        int x = 1 - c.width;
        while (x * x + y * y > c.width * c.width) { ++c.inset[i]; x += 2; }
    }
    for (uint32_t y = 0; y < fb->size.height; ++y)
        memset(fb->index_pixels + (size_t)y * fb->pitch_pixels, 0, fb->size.width);
    for (int i = 0; i < 3; ++i)
        if (!koch_edge(&c, vertices[i], vertices[i+1], params->level)) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}
