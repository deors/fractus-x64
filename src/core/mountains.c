#include "core/mountains.h"
#include "core/plane.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

int fractus_mountain_valid(const fractus_mountain_params *p)
{
    if (!p || (unsigned)p->projection > FRACTUS_FLOW_PROJECTION_CUSTOM || p->level < 4 || p->level > 12 || p->seed < 0 || p->seed > 999999 ||
        (unsigned)p->mode > FRACTUS_TERRAIN_LIT || (unsigned)p->natural > 1 ||
        (unsigned)p->sea > 100 || (unsigned)p->snow > 100 ||
        !(p->roughness >= 0.1 && p->roughness <= 1 && p->height >= 0.1 && p->height <= 3)) return 0;
    for (int i = 0; i < 3; ++i)
        if (!(fabs(p->angles[i]) <= 180)) return 0;
    return !p->window.enabled || (fractus_attractor_window_valid(&p->window) &&
        p->window.xmax-p->window.xmin >= FRACTUS_PLANE_MIN_SPAN &&
        p->window.ymax-p->window.ymin >= FRACTUS_PLANE_MIN_SPAN);
}

void fractus_terrain_clear(fractus_terrain *t)
{
    free(t->heights);
    *t = (fractus_terrain){0};
}

/* Local generator keeps the terrain independent of rand() and the plasma models. */
static float noise(uint32_t *s)
{
    *s = *s * 1664525u + 1013904223u;
    return (float)(*s >> 8) / 8388608.0f - 1.0f;
}

static fractus_status generate(fractus_terrain *t, const fractus_mountain_params *p,
    const fractus_render_progress *progress)
{
    if (t->heights && t->seed == p->seed && t->level == p->level && t->roughness == p->roughness)
        return FRACTUS_STATUS_OK;
    int n = 1 << p->level, pitch = n+1;
    float *a = malloc((size_t)pitch*pitch*sizeof(float));
    if (!a) return FRACTUS_STATUS_ERROR;
    uint32_t seed = (uint32_t)p->seed;
    a[0] = noise(&seed)*0.25f;
    a[n] = noise(&seed)*0.25f;
    a[n*pitch] = noise(&seed)*0.25f;
    a[n*pitch+n] = noise(&seed)*0.25f;
    float amplitude = 1, decay = (float)exp2(p->roughness - 1.45);
    for (int h = n/2; h; h /= 2) {
        int dy = h*pitch;
        for (int y = h; y < n; y += 2*h) {
            for (int x = h; x < n; x += 2*h) {
                int i = y*pitch+x;
                a[i] = (a[i-dy-h]+a[i-dy+h]+a[i+dy-h]+a[i+dy+h])*0.25f + amplitude*noise(&seed);
            }
        }
        /* Shared midpoints are written once. Edges have three neighbours. */
        for (int y = 0; y <= n; y += h) {
            if (!(y % (64*h)) && progress && fractus_render_progress_report(progress,
                    (unsigned)(n/h + y/h)*25/(2*n), 100)) {
                free(a);
                return FRACTUS_STATUS_CANCELLED;
            }
            for (int x = (y/h & 1) ? 0 : h; x <= n; x += 2*h) {
                int i = y*pitch+x;
                float sum = 0;
                int count = 0;
                if (x) { sum += a[i-h]; ++count; }
                if (x < n) { sum += a[i+h]; ++count; }
                if (y) { sum += a[i-dy]; ++count; }
                if (y < n) { sum += a[i+dy]; ++count; }
                a[i] = sum/count + amplitude*noise(&seed);
            }
        }
        amplitude *= decay;
    }
    float lo = a[0], hi = a[0];
    for (int i = 1; i < pitch*pitch; ++i) {
        if (a[i] < lo) lo = a[i];
        if (a[i] > hi) hi = a[i];
    }
    float scale = 1.0f/(hi-lo);
    for (int i = 0; i < pitch*pitch; ++i) a[i] = (a[i]-lo)*scale;
    fractus_terrain_clear(t);
    *t = (fractus_terrain){a,p->seed,p->level,p->roughness};
    return FRACTUS_STATUS_OK;
}

/* Index zero is the background. Reserve 15 material bands with 16 light levels. */
static void terrain_palette(fractus_framebuffer *fb)
{
    fb->palette.entries[0] = (fractus_color_rgba8){12,21,34,255};
    static const uint8_t colours[15][3] = {
        {14,49,100},{16,85,144},{30,130,173},{57,174,189},{217,194,139},
        {160,177,90},{107,151,73},{67,126,60},{49,100,66},{105,104,68},
        {141,115,87},{144,132,116},{164,161,157},{202,207,208},{250,253,255}
    };
    for (int b = 0; b < 15; ++b) {
        for (int i = 0; i < 16; ++i) {
            float k = 0.28f + 0.048f*i;
            fb->palette.entries[16+b*16+i] = (fractus_color_rgba8){
                (uint8_t)(colours[b][0]*k),(uint8_t)(colours[b][1]*k),(uint8_t)(colours[b][2]*k),255};
        }
    }
    fb->palette_dirty = 1;
}

typedef struct vertex { double x, y, depth, h, light; } vertex;
typedef struct scene {
    fractus_framebuffer *fb;
    const fractus_mountain_params *p;
    float *depth;
    double sea, snow, sx, sy;
    vertex basis[3];
    fractus_attractor_window w;
} scene;

static uint8_t colour(const scene *s, double h, int light)
{
    if (h < 0) h = 0;
    if (h > 1) h = 1;
    if (!s->p->natural) return (uint8_t)(16 + (int)(239*h*(0.46+0.036*light)));
    int band;
    if (h < s->sea) band = (int)(4*h/s->sea);
    else if (h >= s->snow) band = 14;
    else band = 4 + (int)(10*(h-s->sea)/(s->snow-s->sea));
    return (uint8_t)(16+16*band+light);
}

static void pixel(scene *s, int x, int y, double z, double h, int light)
{
    size_t i = (size_t)y*s->fb->size.width+x;
    if (z < s->depth[i]) return;
    s->depth[i] = (float)z;
    s->fb->index_pixels[(size_t)y*s->fb->pitch_pixels+x] = colour(s,h,light);
}

static void wire(scene *s, vertex a, vertex b)
{
    double t0 = 0, t1 = 1, dx = b.x-a.x, dy = b.y-a.y;
    if (!fractus_plane_clip_axis(a.x, dx, 0, s->fb->size.width-1, &t0, &t1) ||
        !fractus_plane_clip_axis(a.y, dy, 0, s->fb->size.height-1, &t0, &t1)) return;
    int n = (int)ceil(fmax(fabs(dx),fabs(dy))*(t1-t0));
    if (n < 1) n = 1;
    for (int i = 0; i <= n; ++i) {
        double t = t0+(t1-t0)*i/n;
        int x = (int)round(a.x+t*dx), y = (int)round(a.y+t*dy);
        if ((unsigned)x < s->fb->size.width && (unsigned)y < s->fb->size.height)
            pixel(s,x,y,a.depth+t*(b.depth-a.depth),a.h+t*(b.h-a.h),15);
    }
}

static void triangle(scene *s, vertex a, vertex b, vertex c)
{
    double bx = b.x-a.x, by = b.y-a.y, cx = c.x-a.x, cy = c.y-a.y;
    double det = bx*cy-by*cx;
    if (fabs(det) < 1e-12) return;
    double y0 = fmax(0,ceil(fmin(a.y,fmin(b.y,c.y))));
    double y1 = fmin(s->fb->size.height-1,floor(fmax(a.y,fmax(b.y,c.y))));
    double x0 = fmax(0,ceil(fmin(a.x,fmin(b.x,c.x))));
    double x1 = fmin(s->fb->size.width-1,floor(fmax(a.x,fmax(b.x,c.x))));
    if (x1 < x0 || y1 < y0) return;
    double du = cy/det, dv = -by/det;
    for (int y = (int)y0; y <= (int)y1; ++y) {
        double u = (x0-a.x)*du-(y-a.y)*cx/det;
        double v = (x0-a.x)*dv+(y-a.y)*bx/det;
        for (int x = (int)x0; x <= (int)x1; ++x, u += du, v += dv) {
            if (u < -1e-8 || v < -1e-8 || u+v > 1.00000001) continue;
            pixel(s,x,y,a.depth+u*(b.depth-a.depth)+v*(c.depth-a.depth),
                a.h+u*(b.h-a.h)+v*(c.h-a.h),(int)(0.5+a.light+u*(b.light-a.light)+v*(c.light-a.light)));
        }
    }
}

static vertex project(const scene *s, double x, double y, double h)
{
    double z = (fmax(h,s->sea)-0.5)*s->p->height;
    const vertex *v = s->basis;
    return (vertex){(x*v[0].x+y*v[1].x+z*v[2].x-s->w.xmin)*s->sx,
        (s->w.ymax-x*v[0].y-y*v[1].y-z*v[2].y)*s->sy,
        x*v[0].depth+y*v[1].depth+z*v[2].depth,h,15};
}

static fractus_status draw_mesh(scene *s, const float *a, int n, int preview,
    const fractus_render_progress *progress)
{
    for (int i = 0; i < 3; ++i)
        fractus_flow_project_point_3d(i==0,i==1,i==2,s->p->angles[0],s->p->angles[1],
            s->p->angles[2],&s->basis[i].x,&s->basis[i].y);
    for (int i = 0; i < 3; ++i) {
        vertex b = s->basis[(i+1)%3], c = s->basis[(i+2)%3];
        s->basis[i].depth = b.x*c.y-c.x*b.y;
    }
    size_t count = (size_t)s->fb->size.width*s->fb->size.height;
    if (count > SIZE_MAX/sizeof(float)) return FRACTUS_STATUS_ERROR;
    s->depth = malloc(count*sizeof(float));
    if (!s->depth) return FRACTUS_STATUS_ERROR;
    for (size_t i = 0; i < count; ++i) s->depth[i] = -INFINITY;
    int mesh = s->p->mode == FRACTUS_TERRAIN_WIRE;
    int stride = 1;
    while ((preview && n/stride > 128) || (mesh && n/stride > 16 && s->sx*stride < 3*n))
        stride *= 2;
    vertex *row = malloc((size_t)(n+1)*sizeof(vertex));
    if (!row) { free(s->depth); return FRACTUS_STATUS_ERROR; }
    /* Average slopes across neighbouring vertices and interpolate the light
       across both triangles so the diagonals do not show through. */
    int reach = stride;
    while (reach*4 < n && reach*s->sx < n) reach *= 2;
    fractus_status result = FRACTUS_STATUS_OK;
    for (int j = 0; j <= n; j += stride) {
        if (progress && fractus_render_progress_report(progress,25+75*j/n,100)) {
            result = FRACTUS_STATUS_CANCELLED;
            break;
        }
        vertex left = {0}, diagonal = {0};
        for (int i = 0; i <= n; i += stride) {
            vertex v = project(s,2.0*i/n-1,2.0*j/n-1,a[j*(n+1)+i]);
            if (s->p->mode == FRACTUS_TERRAIN_LIT) {
                int l = i < reach ? 0 : i-reach, r = i+reach > n ? n : i+reach;
                int b = j < reach ? 0 : j-reach, t = j+reach > n ? n : j+reach;
                double scale = s->p->height*n/2;
                double dx = (fmax(a[j*(n+1)+r],s->sea)-fmax(a[j*(n+1)+l],s->sea))*scale/(r-l);
                double dy = (fmax(a[t*(n+1)+i],s->sea)-fmax(a[b*(n+1)+i],s->sea))*scale/(t-b);
                double diffuse = (0.55*dx-0.45*dy+0.70)/sqrt(1+dx*dx+dy*dy);
                v.light = 4+11*fmax(0,diffuse);
            }
            if (mesh) {
                if (i) wire(s,left,v);
                if (j) wire(s,row[i],v);
            } else if (i && j) {
                triangle(s,diagonal,row[i],left);
                triangle(s,v,left,row[i]);
            }
            if (j) diagonal = row[i];
            row[i] = left = v;
        }
    }
    free(row);
    free(s->depth);
    return result;
}

fractus_status fractus_render_mountains(fractus_framebuffer *fb, const fractus_mountain_params *p,
    fractus_terrain *terrain, int preview, const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    if (!fb || !fb->initialized || !fb->index_pixels || fb->size.width < 2 || fb->size.height < 2 ||
        fb->pitch_pixels < fb->size.width || !terrain || !fractus_mountain_valid(p))
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    fractus_status status = generate(terrain,p,progress);
    if (status != FRACTUS_STATUS_OK) return status;
    double w = fb->size.width-1, h = fb->size.height-1;
    scene s = {.fb=fb,.p=p,.sea=p->sea/100.0,.snow=p->snow/100.0,.w=p->window};
    int map = p->mode == FRACTUS_TERRAIN_MAP;
    if (!s.w.enabled) {
        double radius = map ? 1 : sqrt(2+0.25*p->height*p->height);
        double scale = 0.94*fmin(w,h)/(2*radius);
        s.w = (fractus_attractor_window){1,-w/(2*scale),w/(2*scale),-h/(2*scale),h/(2*scale)};
    }
    s.sx = w/(s.w.xmax-s.w.xmin);
    s.sy = h/(s.w.ymax-s.w.ymin);
    if (p->natural) terrain_palette(fb);
    for (uint32_t y = 0; y < fb->size.height; ++y)
        memset(fb->index_pixels+(size_t)y*fb->pitch_pixels,0,fb->size.width);
    int n = 1 << p->level;
    if (map) {
        for (uint32_t y = 0; y < fb->size.height; ++y) {
            if (progress && fractus_render_progress_report(progress,25+75*y/fb->size.height,100))
                return FRACTUS_STATUS_CANCELLED;
            double v = (1+s.w.ymax-y/s.sy)*n/2;
            if (v < 0 || v > n) continue;
            for (uint32_t x = 0; x < fb->size.width; ++x) {
                double u = (1+s.w.xmin+x/s.sx)*n/2;
                if (u < 0 || u > n) continue;
                int i = u == n ? n-1 : (int)u, j = v == n ? n-1 : (int)v;
                const float *a = terrain->heights+j*(n+1)+i;
                double z0 = a[0]+(u-i)*(a[1]-a[0]);
                double z1 = a[n+1]+(u-i)*(a[n+2]-a[n+1]);
                fb->index_pixels[(size_t)y*fb->pitch_pixels+x] = colour(&s,z0+(v-j)*(z1-z0),15);
            }
        }
    } else if (preview && w >= 1600 && h >= 900) {
        /* Use the top-left portion as a half-size scratch surface, then
           expand from the bottom right so unread samples remain intact. */
        fractus_framebuffer small = *fb;
        small.size.width = (fb->size.width+1)/2;
        small.size.height = (fb->size.height+1)/2;
        s.fb = &small;
        s.sx *= 0.5;
        s.sy *= 0.5;
        status = draw_mesh(&s,terrain->heights,n,1,progress);
        if (status == FRACTUS_STATUS_OK) {
            for (int y = (int)h; y >= 0; --y) {
                uint8_t *dst = fb->index_pixels+(size_t)y*fb->pitch_pixels;
                const uint8_t *src = fb->index_pixels+(size_t)(y/2)*fb->pitch_pixels;
                for (int x = (int)w; x >= 0; --x) dst[x] = src[x/2];
            }
        }
    } else status = draw_mesh(&s,terrain->heights,n,preview,progress);
    if (visible) *visible = s.w;
    fb->pixels_dirty = 1;
    return status;
}
