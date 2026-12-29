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
    uint64_t done, side, total;
    unsigned until_report;
    float *depth;
} curve_canvas;

/* Stamp a round pen. Even diameters are centred between pixels. */
static void stamp(const curve_canvas *c, int x, int y, uint8_t color, float z)
{
    fractus_framebuffer *fb = c->fb;
    int left = x - c->width / 2;
    for (int i = 0; i < c->width; ++i) {
        int row = y - c->width / 2 + i;
        if ((unsigned)row >= fb->size.height) continue;
        int start = left + c->inset[i], end = left + c->width - c->inset[i];
        if (start < 0) start = 0;
        if (end > (int)fb->size.width) end = (int)fb->size.width;
        if (start >= end) continue;
        uint8_t *line = fb->index_pixels + (size_t)row * fb->pitch_pixels;
        if (!c->depth) {
            memset(line + start, color, end - start);
        } else {
            float *depth = c->depth + (size_t)row * fb->size.width;
            for (int col = start; col < end; ++col) {
                if (z < depth[col]) continue;
                depth[col] = z;
                line[col] = color;
            }
        }
    }
}

static void depth_segment(const curve_canvas *c, curve_point a, curve_point b, uint8_t color,
    double za, double zb)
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
    int steps = w > -h ? w : -h;
    double z = steps ? za + from * (zb - za) : fmax(za, zb);
    double dz = steps ? (to - from) * (zb - za) / steps : 0;
    for (;;) {
        stamp(c, x, y, color, (float)z);
        z += dz;
        if (x == x1 && y == y1) break;
        int twice = 2 * error;
        if (twice >= h) { error += h; x += step_x; }
        if (twice <= w) { error += w; y += step_y; }
    }
}

static void segment(const curve_canvas *c, curve_point a, curve_point b, uint8_t color)
{
    depth_segment(c, a, b, color, 0, 0);
}

/* Poll by actual work, but report the logical position in the full curve.
   Scale both counters together to fit the shared 32-bit progress callback. */
static int report_shape(curve_canvas *c)
{
    if (!c->progress) return 1;
    if (c->until_report) {
        --c->until_report;
        return 1;
    }
    c->until_report = 255;
    uint64_t block = 1 + (c->total - 1) / UINT32_MAX;
    return !fractus_render_progress_report(c->progress, (uint32_t)(c->done / block),
        (uint32_t)(1 + (c->total - 1) / block));
}

static int koch_edge(curve_canvas *c, curve_point a, curve_point b, int level)
{
    double dx = b.x - a.x, dy = b.y - a.y;
    uint64_t count = UINT64_C(1) << (2 * level);
    /* All remaining bumps fit within half an edge length. */
    if (!level || (fabs(dx) + fabs(dy)) * fmax(c->sx, c->sy) <= 1.0) {
        if (!report_shape(c)) return 0;
        uint64_t i = (c->done + count / 2) % c->side;
        c->done += count;
        if (i >= c->side / 2) i = c->side - 1 - i;
        segment(c, a, b, (uint8_t)(255 - 224 * i / (c->side / 2 - 1)));
        return 1;
    }
    if (level >= 3) {
        /* Successive bumps move at most sqrt(3)/6 * (1 + 1/3 + ...) edge lengths. */
        double margin = 0.5 * (fabs(dx) + fabs(dy));
        if (fmax(a.x,b.x) + margin < c->clip.xmin || fmin(a.x,b.x) - margin > c->clip.xmax ||
            fmax(a.y,b.y) + margin < c->clip.ymin || fmin(a.y,b.y) - margin > c->clip.ymax) {
            c->done += count;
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

static const double radius = 0.86602540378443865; /* sqrt(3)/2 */

static fractus_status init_canvas(curve_canvas *canvas, fractus_framebuffer *fb,
    const fractus_curve_params *params, const fractus_render_progress *progress, int max_level, double width, double height)
{
    if (!fb || !fb->initialized || !fb->index_pixels || fb->size.width < 2 || fb->size.height < 2 ||
        fb->pitch_pixels < fb->size.width || !params || params->level < 1 ||
        params->level > max_level || params->width < 1 || params->width > FRACTUS_CURVE_MAX_WIDTH)
        return FRACTUS_STATUS_INVALID_ARGUMENT;

    double w = fb->size.width - 1, h = fb->size.height - 1;
    fractus_attractor_window window = params->window;
    if (!window.enabled) {
        double scale = 0.9 * fmin(w / width, h / height);
        double x = w / (2 * scale), y = h / (2 * scale);
        window = (fractus_attractor_window){1, -x, x, -y, y};
    }
    if (!fractus_attractor_window_valid(&window) || window.xmax - window.xmin < FRACTUS_PLANE_MIN_SPAN ||
        window.ymax - window.ymin < FRACTUS_PLANE_MIN_SPAN) return FRACTUS_STATUS_INVALID_ARGUMENT;
    curve_canvas c = {.fb = fb, .window = window, .progress = progress, .width = params->width,
        .sx = w / (window.xmax - window.xmin),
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
    *canvas = c;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_render_koch(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    curve_canvas c;
    fractus_status status = init_canvas(&c, fb, params, progress, FRACTUS_KOCH_MAX_LEVEL, 2 * radius, 2);
    if (status != FRACTUS_STATUS_OK) return status;
    c.side = UINT64_C(1) << (2 * params->level);
    c.total = 3 * c.side;
    const curve_point vertices[] = {{0,1}, {-radius,-0.5}, {radius,-0.5}, {0,1}};
    for (int i = 0; i < 3; ++i)
        if (!koch_edge(&c, vertices[i], vertices[i+1], params->level)) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

/* The first child folds left. The second folds right for the Heighway
   dragon and left for the Levy C curve. */
static int folded_edge(curve_canvas *c, curve_point a, curve_point b, int turn, int second_turn, int level)
{
    double dx = b.x - a.x, dy = b.y - a.y;
    uint64_t count = UINT64_C(1) << level;
    /* A fold halves the squared length. Keep each child at least three
       pen widths long on the narrower scale to separate nearby strokes. */
    double scale = fmin(c->sx, c->sy);
    if (!level || (dx*dx + dy*dy) * scale * scale < 18.0 * c->width * c->width) {
        if (!report_shape(c)) return 0;
        double position = (double)(c->done + count / 2) / (double)(c->total - 1);
        segment(c, a, b, (uint8_t)(31 + round(224 * position)));
        c->done += count;
        return 1;
    }
    /* Descendant offsets sum to at most (1/2)/(1-1/sqrt(2)) edge lengths. */
    double margin = 1.71 * (fabs(dx) + fabs(dy));
    if (fmax(a.x,b.x) + margin < c->clip.xmin || fmin(a.x,b.x) - margin > c->clip.xmax ||
        fmax(a.y,b.y) + margin < c->clip.ymin || fmin(a.y,b.y) - margin > c->clip.ymax) {
        c->done += count;
        return 1;
    }
    curve_point fold = {(a.x + b.x - turn * dy) / 2, (a.y + b.y + turn * dx) / 2};
    return folded_edge(c, a, fold, 1, second_turn, level - 1) &&
           folded_edge(c, fold, b, second_turn, second_turn, level - 1);
}

fractus_status fractus_render_heighway_dragon(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    curve_canvas c;
    fractus_status status = init_canvas(&c, fb, params, progress, FRACTUS_DRAGON_MAX_LEVEL, 3, 2);
    if (status != FRACTUS_STATUS_OK) return status;
    c.total = UINT64_C(1) << params->level;
    curve_point a = {-5.0/6, -1.0/3}, b = {7.0/6, -1.0/3};
    if (!folded_edge(&c, a, b, 1, -1, params->level)) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_render_levy_c(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    curve_canvas c;
    fractus_status status = init_canvas(&c, fb, params, progress, FRACTUS_LEVY_MAX_LEVEL, 2.5, 4);
    if (status != FRACTUS_STATUS_OK) return status;
    c.total = UINT64_C(1) << params->level;
    /* Centre the limiting C with the opening to the right. */
    curve_point a = {0.75, -1}, b = {0.75, 1};
    if (!folded_edge(&c, a, b, 1, 1, params->level)) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

static int grid_point(curve_canvas *c, curve_point *previous, double x, double y)
{
    curve_point point = {x, y};
    if (c->done) {
        if (!report_shape(c)) return 0;
        double position = (double)(c->done - 1) / (double)(c->total - 1);
        segment(c, *previous, point, (uint8_t)(31 + round(224 * position)));
    }
    *previous = point;
    ++c->done;
    return 1;
}

/* Signed offsets hx and hy identify the exit corner of a skipped block. */
static int skip_grid_block(curve_canvas *c, curve_point *previous, double x, double y,
    double hx, double hy, uint64_t cells)
{
    /* Include the incoming connector, which spans one cell spacing. */
    double margin = fabs(hx) + 1.0 / c->side;
    if (x + margin < c->clip.xmin || x - margin > c->clip.xmax ||
        y + margin < c->clip.ymin || y - margin > c->clip.ymax) {
        previous->x = x + hx - copysign(1.0 / c->side, hx);
        previous->y = y + hy - copysign(1.0 / c->side, hy);
        c->done += cells;
        return 1;
    }
    return 0;
}

/* Visit cell centres in a serpentine pattern. The signed half-sides
   reflect alternate rows and columns so successive blocks join at neighbours. */
static int peano_block(curve_canvas *c, curve_point *previous, double x, double y,
    double hx, double hy, uint64_t cells)
{
    if (cells > 1) {
        if (skip_grid_block(c, previous, x, y, hx, hy, cells)) return 1;
        hx /= 3;
        hy /= 3;
        for (int row = -1; row <= 1; ++row) {
            double dx = row == 0 ? -hx : hx;
            for (int col = -1; col <= 1; ++col) {
                if (!peano_block(c, previous, x + 2 * col * dx, y + 2 * row * hy,
                        dx, col == 0 ? -hy : hy, cells / 9)) return 0;
            }
        }
        return 1;
    }
    return grid_point(c, previous, x, y);
}

/* Follow a U through the quadrants. Swap axes in the first and last
   quadrants and reverse both directions in the last one. */
static int hilbert_block(curve_canvas *c, curve_point *previous, double x, double y,
    double half, int swapped, uint64_t cells)
{
    if (cells == 1) return grid_point(c, previous, x, y);
    double exit_x = swapped ? -half : half;
    if (skip_grid_block(c, previous, x, y, exit_x, -exit_x, cells)) return 1;
    double h = half / 2, d = exit_x / 2;
    cells /= 4;
    return hilbert_block(c, previous, x-h, y-h, h, !swapped, cells) &&
           hilbert_block(c, previous, x-d, y+d, h, swapped, cells) &&
           hilbert_block(c, previous, x+h, y+h, h, swapped, cells) &&
           hilbert_block(c, previous, x+d, y-d, -h, !swapped, cells);
}

static fractus_status render_grid(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible, int factor, int maximum)
{
    curve_canvas c;
    fractus_status status = init_canvas(&c, fb, params, progress, maximum, 2, 2);
    if (status != FRACTUS_STATUS_OK) return status;
    /* Keep adjacent passes at least three pen widths apart. */
    c.side = factor;
    double pixels = 2 * fmin(c.sx, c.sy);
    for (int i = 1; i < params->level && pixels >= 3.0 * factor * c.width * c.side; ++i)
        c.side *= factor;
    c.total = c.side * c.side - 1;
    curve_point previous = {0, 0};
    int complete = factor == 2 ? hilbert_block(&c, &previous, 0, 0, 1, 0, c.total + 1) :
        peano_block(&c, &previous, 0, 0, 1, 1, c.total + 1);
    if (!complete) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_render_peano(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    return render_grid(fb, params, progress, visible, 3, FRACTUS_PEANO_MAX_LEVEL);
}

fractus_status fractus_render_hilbert_2d(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    return render_grid(fb, params, progress, visible, 2, FRACTUS_HILBERT_2D_MAX_LEVEL);
}

/* Project the three basis vectors once. All subsequent subdivision is
   linear in screen coordinates and depth. */
typedef struct spatial_vector { double x, y, z; } spatial_vector;

static spatial_vector scaled(spatial_vector v, double k)
{
    return (spatial_vector){v.x*k, v.y*k, v.z*k};
}

static spatial_vector offset_vertex(spatial_vector p, const spatial_vector axes[3], int corner, double h)
{
    for (int j = 0; j < 3; ++j) {
        double d = (corner & (4 >> j)) ? h : -h;
        p.x += axes[j].x * d;
        p.y += axes[j].y * d;
        p.z += axes[j].z * d;
    }
    return p;
}

static int hilbert_cube(curve_canvas *c, spatial_vector *prev, spatial_vector centre,
    const spatial_vector axes[3], double half, uint64_t cells)
{
    if (cells == 1) {
        if (c->done) {
            if (!report_shape(c)) return 0;
            double t = (double)(c->done - 1) / (double)(c->total - 1);
            depth_segment(c, (curve_point){prev->x, prev->y}, (curve_point){centre.x, centre.y},
                (uint8_t)(31 + round(224 * t)), prev->z, centre.z);
        }
        *prev = centre;
        ++c->done;
        return 1;
    }
    /* Bounding sphere plus one incoming edge. The exit lies at (+,-,-). */
    double margin = 1.733 * half + 2.0 / c->side;
    if (centre.x + margin < c->clip.xmin || centre.x - margin > c->clip.xmax ||
        centre.y + margin < c->clip.ymin || centre.y - margin > c->clip.ymax) {
        *prev = offset_vertex(centre, axes, 4, half - 1.0 / c->side);
        c->done += cells;
        return 1;
    }
    /* Signed permutations of the local axes in reflected Gray code order. */
    static const int orientation[8][3] = {
        {3,1,2}, {2,1,3}, {1,2,3}, {-3,2,-1},
        {3,2,1}, {1,2,3}, {-2,-1,3}, {-3,-1,2}
    };
    for (int i = 0; i < 8; ++i) {
        spatial_vector next = offset_vertex(centre, axes, i ^ (i >> 1), half / 2);
        spatial_vector child[3];
        for (int j = 0; j < 3; ++j) {
            int k = orientation[i][j];
            child[j] = scaled(axes[abs(k)-1], k < 0 ? -1 : 1);
        }
        if (!hilbert_cube(c, prev, next, child, half / 2, cells / 8)) return 0;
    }
    return 1;
}

fractus_status fractus_render_hilbert_3d(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    if (!params || (unsigned)params->projection > FRACTUS_FLOW_PROJECTION_CUSTOM)
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    spatial_vector axes[3] = {{0}};
    for (int i = 0; i < 3; ++i) {
        if (!isfinite(params->angles[i])) return FRACTUS_STATUS_INVALID_ARGUMENT;
        if (params->projection == FRACTUS_FLOW_PROJECTION_CUSTOM) {
            fractus_flow_project_point_3d(i == 0, i == 1, i == 2, params->angles[0],
                params->angles[1], params->angles[2], &axes[i].x, &axes[i].y);
        } else {
            axes[i].x = i == (params->projection == FRACTUS_FLOW_PROJECTION_YZ ? 1 : 0);
            axes[i].y = i == (params->projection == FRACTUS_FLOW_PROJECTION_XY ? 1 : 2);
        }
    }
    for (int i = 0; i < 3; ++i) {
        int j = (i+1)%3, k = (i+2)%3;
        axes[i].z = axes[j].x * axes[k].y - axes[k].x * axes[j].y;
    }
    curve_canvas c;
    /* A fixed bounding sphere keeps the whole cube in frame during rotation. */
    double span = 2 * sqrt(3.0);
    fractus_status status = init_canvas(&c, fb, params, progress, FRACTUS_HILBERT_3D_MAX_LEVEL, span, span);
    if (status != FRACTUS_STATUS_OK) return status;
    /* Projected stroke length grows fourfold per subdivision. */
    double pixels = 2 * fmin(c.sx, c.sy);
    c.side = 2;
    for (int i = 1; i < params->level && pixels >= 6.0 * c.width * c.side * c.side; ++i)
        c.side *= 2;
    c.total = c.side * c.side * c.side - 1;
    size_t n = (size_t)fb->size.width * fb->size.height;
    if (n > SIZE_MAX / sizeof(float)) return FRACTUS_STATUS_ERROR;
    c.depth = malloc(n * sizeof(float));
    if (!c.depth) return FRACTUS_STATUS_ERROR;
    for (size_t i = 0; i < n; ++i) c.depth[i] = -INFINITY;
    spatial_vector origin = {0}, previous = {0};
    int complete = hilbert_cube(&c, &previous, origin, axes, 1, c.total + 1);
    free(c.depth);
    if (!complete) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

static int gosper_edge(curve_canvas *c, curve_point a, curve_point b, int reverse, uint64_t count)
{
    if (count == 1) {
        if (!report_shape(c)) return 0;
        double t = (double)c->done++ / (double)(c->total - 1);
        segment(c, a, b, (uint8_t)(31 + round(224 * t)));
        return 1;
    }
    double dx = b.x - a.x, dy = b.y - a.y;
    /* The largest perpendicular offset is 5*sqrt(3)/14. Successive
       offsets shrink by 1/sqrt(7), so their sum is below one edge. */
    double margin = fabs(dx) + fabs(dy);
    if (fmax(a.x,b.x) + margin < c->clip.xmin || fmin(a.x,b.x) - margin > c->clip.xmax ||
        fmax(a.y,b.y) + margin < c->clip.ymin || fmin(a.y,b.y) - margin > c->clip.ymax) {
        c->done += count;
        return 1;
    }
    /* A -> A-B--B+A++AA+B- in coordinates (x, y*sqrt(3))/14.
       B traverses the reversed pattern with A and B exchanged. */
    static const int vertices[8][2] = {
        {0,0}, {5,1}, {9,-1}, {4,-2}, {3,-5}, {8,-4}, {13,-3}, {14,0}
    };
    static const int pattern[7] = {0,1,1,0,0,0,1};
    curve_point start = a;
    for (int i = 0; i < 7; ++i) {
        int j = reverse ? 6-i : i;
        int k = reverse ? j : j+1;
        double u = (reverse ? 14-vertices[k][0] : vertices[k][0]) / 14.0;
        double v = vertices[k][1] * (reverse ? -radius : radius) / 7.0;
        curve_point end = i == 6 ? b : (curve_point){a.x + u*dx - v*dy, a.y + u*dy + v*dx};
        if (!gosper_edge(c, start, end, reverse ^ pattern[j], count / 7)) return 0;
        start = end;
    }
    return 1;
}

fractus_status fractus_render_gosper(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    curve_canvas c;
    fractus_status status = init_canvas(&c, fb, params, progress, FRACTUS_GOSPER_MAX_LEVEL, 2.3, 2.4);
    if (status != FRACTUS_STATUS_OK) return status;
    /* Keep a gap of at least two pen widths on the triangular lattice. */
    double spacing = 2 * radius * fmin(c.sx, c.sy) / sqrt(7.0);
    c.total = 7;
    for (int i = 1; i < params->level && spacing >= 3 * c.width * sqrt(7.0); ++i) {
        spacing /= sqrt(7.0);
        c.total *= 7;
    }
    curve_point a = {-1, 1 / sqrt(3.0)}, b = {1, a.y};
    if (!gosper_edge(&c, a, b, 0, c.total)) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

static int sierpinski_triangle(curve_canvas *c, double x, double y, double half_width,
    double height, uint64_t count)
{
    /* The three children stay inside the parent's bounds, including the pen margin. */
    if (x + half_width < c->clip.xmin || x - half_width > c->clip.xmax ||
        y + height < c->clip.ymin || y > c->clip.ymax) {
        c->done += count;
        return 1;
    }
    /* At this scale the next central opening is smaller than one pixel. */
    if (count == 1 || (half_width * c->sx <= 1 && height * c->sy <= 2)) {
        if (!report_shape(c)) return 0;
        curve_point left = {x - half_width, y}, right = {x + half_width, y}, top = {x, y + height};
        uint8_t color = (uint8_t)(31 + round(224 * (y + 0.75) / (1.5 - height)));
        segment(c, left, right, color);
        segment(c, right, top, color);
        segment(c, top, left, color);
        c->done += count;
        return 1;
    }
    double dx = half_width / 2, dy = height / 2;
    return sierpinski_triangle(c, x - dx, y, dx, dy, count / 3) &&
           sierpinski_triangle(c, x + dx, y, dx, dy, count / 3) &&
           sierpinski_triangle(c, x, y + dy, dx, dy, count / 3);
}

fractus_status fractus_render_sierpinski_triangle(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    curve_canvas c;
    fractus_status status = init_canvas(&c, fb, params, progress, FRACTUS_TRIANGLE_MAX_LEVEL, 2 * radius, 1.5);
    if (status != FRACTUS_STATUS_OK) return status;
    c.total = 1;
    for (int i = 0; i < params->level; ++i) c.total *= 3;
    if (!sierpinski_triangle(&c, 0, -0.75, radius, 1.5, c.total)) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

static int sierpinski_carpet(curve_canvas *c, double x, double y, double half, uint64_t count)
{
    if (x + half < c->clip.xmin || x - half > c->clip.xmax ||
        y + half < c->clip.ymin || y - half > c->clip.ymax) {
        c->done += count;
        return 1;
    }
    /* Stop before the next removed square becomes subpixel. */
    if (count == 1 || (half * c->sx <= 1.5 && half * c->sy <= 1.5)) {
        if (!report_shape(c)) return 0;
        curve_point a = {x - half, y - half}, b = {x + half, y - half};
        curve_point d = {x - half, y + half}, e = {x + half, y + half};
        /* Square distance from the central opening to the outermost row. */
        double distance = (fmax(fabs(x), fabs(y)) - 1.0 / 3) / (2.0 / 3);
        uint8_t color = (uint8_t)(255 - round(224 * distance));
        if (count > 1) {
            /* The remaining grid lines are less than one pixel apart. Cover
               their footprint instead of leaving a false hole in the middle. */
            int left = (int)round((a.x - c->window.xmin) * c->sx);
            int right = (int)round((b.x - c->window.xmin) * c->sx);
            int top = (int)round((c->window.ymax - d.y) * c->sy);
            int bottom = (int)round((c->window.ymax - a.y) * c->sy);
            for (int row = top; row <= bottom; ++row)
                for (int col = left; col <= right; ++col) stamp(c, col, row, color, 0);
        } else {
            segment(c, a, b, color);
            segment(c, b, e, color);
            segment(c, e, d, color);
            segment(c, d, a, color);
        }
        c->done += count;
        return 1;
    }
    double child = half / 3;
    for (int row = -1; row <= 1; ++row) {
        for (int col = -1; col <= 1; ++col) {
            if (!row && !col) continue;
            if (!sierpinski_carpet(c, x + col * 2 * child, y + row * 2 * child, child, count / 8))
                return 0;
        }
    }
    return 1;
}

fractus_status fractus_render_sierpinski_carpet(fractus_framebuffer *fb, const fractus_curve_params *params,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    curve_canvas c;
    fractus_status status = init_canvas(&c, fb, params, progress, FRACTUS_CARPET_MAX_LEVEL, 2, 2);
    if (status != FRACTUS_STATUS_OK) return status;
    c.total = UINT64_C(1) << (3 * params->level);
    if (!sierpinski_carpet(&c, 0, 0, 1, c.total)) return FRACTUS_STATUS_CANCELLED;
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}
