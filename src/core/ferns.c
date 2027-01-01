#include "core/ferns.h"
#include <math.h>
#include <string.h>

const char *const fractus_fern_names[FERN_COUNT] = {
    [FERN_BARNSLEY]="Barnsley clásico", [FERN_MODIFIED]="Barnsley modificado",
    [FERN_CULCITA]="Culcita", [FERN_FISHBONE]="Fishbone", [FERN_CYCLOSORUS]="Cyclosorus"
};

const char *fractus_fern_credit(int model)
{
    static const char *const credits[FERN_COUNT] = {
        [FERN_BARNSLEY]="Michael F. Barnsley",
        [FERN_MODIFIED]="Nemanja Stojanović",
        [FERN_CULCITA]="Marcus Volz",
        [FERN_FISHBONE]="Vladimir Ilievski",
        [FERN_CYCLOSORUS]="David y Christopher Nicholls"
    };
    return (unsigned)model < FERN_COUNT ? credits[model] : "";
}

const char *const fractus_fern_sources[FERN_COUNT] = {
    [FERN_BARNSLEY]="https://en.wikipedia.org/wiki/Barnsley_fern",
    [FERN_MODIFIED]="https://matematika.pmf.uns.ac.rs/wp-content/uploads/zavrsni-radovi/primenjena_matematika/NemanjaStojanovic.pdf#page=30",
    [FERN_CULCITA]="https://github.com/marcusvolz/mathart#fractal-ferns",
    [FERN_FISHBONE]="https://ilievskiv.github.io/visualizations/2023-01-13-barnsley-fern/",
    [FERN_CYCLOSORUS]="https://en.wikipedia.org/wiki/Barnsley_fern"
};

/* x' = ax + by + e, y' = cx + dy + g. Weights are percentages. */
const fractus_affine_map fractus_fern_maps[FERN_COUNT][4] = {
    [FERN_BARNSLEY] = {
        {0,0,0,.16,0,0,1},
        {.85,.04,-.04,.85,0,1.6,85},
        {.20,-.26,.23,.22,0,1.6,7},
        {-.15,.28,.26,.24,0,.44,7}
    },
    [FERN_MODIFIED] = {
        {0,0,0,.2,0,-.12,1},
        {.845,.035,-.035,.82,0,1.6,85},
        {.2,-.31,.255,.245,0,.29,7},
        {-.15,.24,.25,.20,0,.68,7}
    },
    [FERN_CULCITA] = {
        {0,0,0,.25,0,-.14,2},
        {.85,.02,-.02,.83,0,1,84},
        {.09,-.28,.3,.11,0,.6,7},
        {-.09,.28,.3,.09,0,.7,7}
    },
    [FERN_FISHBONE] = {
        {0,0,0,.25,0,-.4,2},
        {.95,.002,-.002,.93,-.002,.5,84},
        {.035,-.11,.27,.01,-.05,.005,7},
        {-.04,.11,.27,.01,.047,.06,7}
    },
    [FERN_CYCLOSORUS] = {
        {0,0,0,.25,0,-.4,2},
        {.95,.005,-.005,.93,-.002,.5,84},
        {.035,-.2,.16,.04,-.09,.02,7},
        {-.04,.2,.16,.04,.083,.12,7}
    }
};

fractus_fern_params fractus_fern_preset(int model)
{
    return (fractus_fern_params){.model=model,.exponent=6,.seed=1,.width_percent=100,
        .bend=model == FERN_FISHBONE ? 20 : 0,.angle=model == FERN_FISHBONE ? 60 : 90};
}

uint64_t fractus_fern_points(int exponent)
{
    if (exponent < 2 || exponent > 12) return 0;
    uint64_t n = 1;
    while (exponent--) n *= 10;
    return n;
}

int fractus_fern_valid(const fractus_fern_params *p)
{
    return p && (unsigned)p->model < FERN_COUNT && fractus_fern_points(p->exponent) &&
        (unsigned)p->angle <= 360 && (unsigned)p->seed <= 999999 && (unsigned)p->palette < FERN_PALETTES &&
        p->bend >= -100 && p->bend <= 100 && p->width_percent >= 25 && p->width_percent <= 200 &&
        (!p->window.enabled || fractus_attractor_window_valid(&p->window));
}

typedef struct { double x,y; uint32_t seed; } point;

typedef struct { double x,y; } position;

static position project(point q, double width, double c, double s)
{
    double x = q.x*width;
    return (position){c*x-s*q.y, s*x+c*q.y};
}

void fractus_fern_transforms(const fractus_fern_params *p, fractus_affine_map maps[4])
{
    memcpy(maps,fractus_fern_maps[p->model],sizeof fractus_fern_maps[0]);
    maps[1].b += p->bend*.001;
    maps[1].c -= p->bend*.001;
}

static int advance(point *p, const fractus_affine_map maps[4], uint32_t block)
{
    p->seed = 1664525u*p->seed + 1013904223u;
    /* Preserve existing seeds but avoid repeating the same choices every 2^32 points. */
    uint32_t sample = p->seed ^ (block*0x9e3779b9u);
    unsigned draw = (unsigned)(((uint64_t)sample*100) >> 32);
    int i = 0;
    while (i < 3 && draw >= maps[i].weight) draw -= maps[i++].weight;
    const fractus_affine_map *m = &maps[i];
    double x = p->x;
    p->x = m->a*x + m->b*p->y + m->e;
    p->y = m->c*x + m->d*p->y + m->f;
    return i;
}

static void fern_palette(fractus_framebuffer *fb, int mode)
{
    if (mode == FERN_FRACTUS) return;
    fb->palette.entries[0] = (fractus_color_rgba8){9,24,24,255};
    for (int i = 0; i < 240; ++i) {
        double t = i/239.0;
        fb->palette.entries[16+i] = (fractus_color_rgba8){
            (uint8_t)(25+193*t*t),(uint8_t)(129+112*t),(uint8_t)(85+34*t),255};
    }
    if (mode == FERN_DEPTH) {
        /* A full turn every 24 levels keeps adjacent fronds distinguishable. */
        for (int i = 0; i < 240; ++i) {
            double t = (i%24)*6.283185307179586/24;
            fb->palette.entries[16+i] = (fractus_color_rgba8){
                (uint8_t)(155+95*cos(t)), (uint8_t)(155+95*cos(t-2.0943951024)),
                (uint8_t)(155+95*cos(t+2.0943951024)), 255};
        }
    } else if (mode == FERN_MAPS) {
        const fractus_color_rgba8 colors[] = {
            {254,201,87,255},{98,204,114,255},{72,202,221,255},{248,126,101,255}};
        memcpy(fb->palette.entries+16,colors,sizeof colors);
    }
    fb->palette_dirty = 1;
}

fractus_status fractus_render_fern(fractus_framebuffer *fb, const fractus_fern_params *p,
    const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    if (!fb || !fb->initialized || !fb->index_pixels || fb->size.width < 2 || fb->size.height < 2 ||
        fb->pitch_pixels < fb->size.width || !fractus_fern_valid(p)) return FRACTUS_STATUS_INVALID_ARGUMENT;
    fractus_affine_map maps[4];
    fractus_fern_transforms(p,maps);
    double width = p->width_percent*.01;
    /* The reference maps grow up the Y axis. Rotate only the final coordinates. */
    double radians = (p->angle-90)*0.017453292519943295;
    double c = cos(radians), s = sin(radians);
    if (p->angle % 90 == 0) {
        c = round(c);
        s = round(s);
    }
    double w = fb->size.width-1, h = fb->size.height-1;
    fractus_attractor_window v = p->window;
    point q = {0,0,(uint32_t)p->seed};
    unsigned depth = 0;
    for (int i = 0; i < 64; ++i) depth = advance(&q,maps,0) == 1 ? depth+1 : 0;
    if (!v.enabled) {
        /* Use an independent copy so framing never consumes drawing points. */
        point sample = q;
        position pos = project(q,width,c,s);
        double xmin = pos.x, xmax = pos.x, ymin = pos.y, ymax = pos.y;
        for (int i = 0; i < 65536; ++i) {
            advance(&sample,maps,0);
            pos = project(sample,width,c,s);
            xmin = fmin(xmin,pos.x); xmax = fmax(xmax,pos.x);
            ymin = fmin(ymin,pos.y); ymax = fmax(ymax,pos.y);
        }
        double cx = (xmin+xmax)/2, cy = (ymin+ymax)/2;
        double scale = .53*fmax((xmax-xmin)/w,(ymax-ymin)/h);
        v = (fractus_attractor_window){1,cx-w*scale,cx+w*scale,cy-h*scale,cy+h*scale};
    }
    double sx = w/(v.xmax-v.xmin), sy = h/(v.ymax-v.ymin);
    if (!isfinite(sx) || !isfinite(sy)) return FRACTUS_STATUS_INVALID_ARGUMENT;
    fern_palette(fb,p->palette);
    for (uint32_t y = 0; y < fb->size.height; ++y)
        memset(fb->index_pixels+(size_t)y*fb->pitch_pixels,0,fb->size.width);
    uint64_t n = fractus_fern_points(p->exponent);
    /* Report blocks to keep the shared 32-bit progress callback in range. */
    const uint32_t block_size = 16384;
    uint32_t blocks = (uint32_t)((n+block_size-1)/block_size);
    for (uint64_t i = 0; i < n; ++i) {
        if (!(i % block_size) && fractus_render_progress_report(progress,(uint32_t)(i/block_size),blocks))
            return FRACTUS_STATUS_CANCELLED;
        int map = advance(&q,maps,(uint32_t)(i >> 32));
        /* Off-screen points still contribute to the symbolic address. */
        if (p->palette == FERN_DEPTH) depth = map == 1 ? depth+1 : 0;
        position pos = project(q,width,c,s);
        if (pos.x < v.xmin || pos.x > v.xmax || pos.y < v.ymin || pos.y > v.ymax) continue;
        size_t col = (size_t)((pos.x-v.xmin)*sx+.5), row = (size_t)((v.ymax-pos.y)*sy+.5);
        uint8_t *pixel = fb->index_pixels+row*fb->pitch_pixels+col;
        if (p->palette == FERN_MAPS) *pixel = (uint8_t)(16+map);
        else if (p->palette == FERN_DEPTH) *pixel = (uint8_t)(16+depth%240);
        else if (!*pixel) *pixel = 16;
        else if (*pixel < 255) *pixel += (uint8_t)(1+(255-*pixel)/24);
    }
    if (visible) *visible = v;
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}
