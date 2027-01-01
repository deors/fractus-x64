#include "core/honda.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct { double x, y, z; } vec;
typedef struct honda_branch { vec a, b; int order; uint32_t subtree; } branch;
static const double rad = 0.017453292519943295;

fractus_honda_params fractus_honda_preset(int model)
{
    static const fractus_honda_params presets[] = {
        {HONDA_SYMMETRIC, 12, 14, 0, 1, 1, {.72,.72}, {-28,28}, 0, {0}, {0}, 0, 1, FRACTUS_FLOW_PROJECTION_XY, 0, 100, 0},
        {HONDA_ASYMMETRIC, 13, 16, 0, 1, 1, {.78,.65}, {-19,39}, 0, {0}, {0}, 0, 1, FRACTUS_FLOW_PROJECTION_XY, 0, 100, 0},
        {HONDA_SHRUB, 12, 12, 0, 1, 1, {.75,.76}, {-51,47}, 0, {0}, {0}, 0, 1, FRACTUS_FLOW_PROJECTION_XY, 0, 100, 0},
        {HONDA_MONOPODIAL, 14, 18, 0, 1, 1, {.90,.62}, {0,48}, 137.5, {12,25,0}, {0}, 0, 1, FRACTUS_FLOW_PROJECTION_CUSTOM, 0, 100, 0},
        {HONDA_SYMPODIAL, 13, 18, 0, 1, 1, {.77,.76}, {-29,34}, 90, {15,25,0}, {0}, 0, 1, FRACTUS_FLOW_PROJECTION_CUSTOM, 0, 100, 0},
        {HONDA_BUSH, 13, 14, 0, 1, 1, {.78,.79}, {-54,52}, 110, {18,20,0}, {0}, 0, 1, FRACTUS_FLOW_PROJECTION_CUSTOM, 0, 100, 0}
    };
    return presets[(unsigned)model < HONDA_COUNT ? model : 0];
}

int fractus_honda_valid(const fractus_honda_params *p)
{
    if (!p || (unsigned)p->projection > FRACTUS_FLOW_PROJECTION_CUSTOM || (unsigned)p->model >= HONDA_COUNT || p->level < 1 || p->level > 20 ||
        (unsigned)p->branching > 100 || (unsigned)p->termination > 100 ||
        p->width < 1 || p->width > 100 || (unsigned)p->variation > 100 ||
        (unsigned)p->seed > 999999 || (unsigned)p->palette >= HONDA_PALETTE_COUNT ||
        (unsigned)p->leaves >= HONDA_LEAF_COUNT || !(p->season_phase >= 0 && p->season_phase < 4) ||
        !(p->growth >= 0 && p->growth <= 1) ||
        !(p->divergence >= 0 && p->divergence <= 360)) return 0;
    for (int i = 0; i < 2; ++i)
        if (!(p->ratio[i] >= .1 && p->ratio[i] <= .99 && fabs(p->angle[i]) <= 90)) return 0;
    for (int i = 0; i < 3; ++i) if (!(fabs(p->rotation[i]) <= 180)) return 0;
    return !p->window.enabled || fractus_attractor_window_valid(&p->window);
}

/* A path has a stable id even if its sibling is pruned. Keep these draws
   separate from the existing sequence for length and angle variation. */
static double chance(uint32_t key)
{
    key ^= key >> 16;
    key *= 0x7feb352du;
    key ^= key >> 15;
    key *= 0x846ca68bu;
    key ^= key >> 16;
    return key * (100.0 / 4294967296.0);
}

static unsigned children(const fractus_honda_params *p, uint32_t path)
{
    uint32_t key = 0x243f6a88u + (uint32_t)p->seed * 0x9e3779b9u + 3u*path;
    if (p->termination && chance(key) < p->termination) return 0;
    if (p->branching == 100 || chance(key+1) < p->branching) return 3;
    return chance(key+2) < 50 ? 1 : 2;
}

static uint32_t count_tree(const fractus_honda_params *p, uint32_t path, int levels)
{
    if (levels == 1) return 1;
    unsigned mask = children(p,path);
    uint32_t count = 1;
    if (mask & 1) count += count_tree(p,2*path,levels-1);
    if (mask & 2) count += count_tree(p,2*path+1,levels-1);
    return count;
}

uint32_t fractus_honda_segments(const fractus_honda_params *p)
{
    if (!p || p->level < 1 || p->level > 20) return 0;
    if (!p->termination && p->branching == 100) return (1u<<p->level)-1;
    return count_tree(p,1,p->level);
}

/* Mean of min(R, .999)^d for the uniform length jitter used by grow(). */
static double mean_power(double ratio, double variation, double d)
{
    if (!variation) return pow(ratio,d);
    double lo = ratio*(1-variation), hi = ratio*(1+variation);
    double cap = fmin(.999,hi);
    return ((pow(cap,d+1)-pow(lo,d+1))/(d+1) + (hi-cap)*pow(cap,d))/(hi-lo);
}

/* Similarity exponent of the ideal recursive law, before overlaps.
   A single surviving child uses either contraction with equal probability. */
double fractus_honda_dimension(const fractus_honda_params *p)
{
    double offspring = (100-p->termination)*(100+p->branching)/10000.0;
    if (offspring <= 1) return 0;
    /* All contractions are <= .999, so even two maximal children give an upper bound. */
    double lo = 0, hi = log(.5)/log(.999), variation = .0015*p->variation;
    for (int i = 0; i < 48; ++i) {
        double d = (lo+hi)*.5;
        double sum = mean_power(p->ratio[0],variation,d) + mean_power(p->ratio[1],variation,d);
        if (.5*offspring*sum > 1) lo = d;
        else hi = d;
    }
    return (lo+hi)*.5;
}

void fractus_honda_clear(fractus_honda_cache *cache)
{
    free(cache->branches);
    *cache = (fractus_honda_cache){0};
}

static vec combine(vec a, double s, vec b, double t)
{
    return (vec){a.x*s+b.x*t, a.y*s+b.y*t, a.z*s+b.z*t};
}

static vec cross(vec a, vec b)
{
    return (vec){a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}

static double dot(vec a, vec b) { return a.x*b.x + a.y*b.y + a.z*b.z; }

typedef struct {
    branch *out;
    const fractus_honda_params *p;
    const fractus_render_progress *progress;
    uint32_t count, total, seed;
    vec low, high;
} growth;

static double jitter(growth *g)
{
    g->seed = 1664525u * g->seed + 1013904223u;
    return (g->seed / 2147483648.0 - 1) * g->p->variation / 100.0;
}

/* Each fork carries a local orthogonal frame. Rotation of the lateral axis
   changes the next branching plane without changing the branch length. */
static int grow(growth *g, vec start, vec direction, vec side, double length, int order, uint32_t path)
{
    if (!(g->count % 4096) && fractus_render_progress_report(g->progress,g->count,2*g->total)) return 0;
    vec end = combine(start,1,direction,length);
    uint32_t root = g->count++;
    g->out[root] = (branch){start,end,order,1};
    g->low = (vec){fmin(g->low.x,end.x),fmin(g->low.y,end.y),fmin(g->low.z,end.z)};
    g->high = (vec){fmax(g->high.x,end.x),fmax(g->high.y,end.y),fmax(g->high.z,end.z)};
    const fractus_honda_params *p = g->p;
    if (order+1 == p->level) return 1;
    unsigned mask = children(p,path);
    for (int i = 0; i < 2; ++i) {
        if (!(mask & (1u<<i))) continue;
        double a = (p->angle[i] + 12*jitter(g))*rad;
        double twist = p->model >= HONDA_MONOPODIAL ? (p->divergence + 20*jitter(g))*rad : 0;
        vec child = combine(direction,cos(a),side,sin(a));
        vec lateral = combine(side,cos(a),direction,-sin(a));
        lateral = combine(lateral,cos(twist),cross(child,lateral),sin(twist));
        double ratio = fmin(.999,p->ratio[i]*(1+.15*jitter(g)));
        if (!grow(g,end,child,lateral,length*ratio,order+1,2*path+i)) return 0;
    }
    g->out[root].subtree = g->count-root;
    return 1;
}

static fractus_status generate(fractus_honda_cache *cache, const fractus_honda_params *p,
    const fractus_render_progress *progress)
{
    const fractus_honda_params *q = &cache->source;
    if (cache->branches && q->model == p->model && q->level == p->level && q->seed == p->seed &&
        q->branching == p->branching && q->termination == p->termination &&
        q->variation == p->variation && q->divergence == p->divergence &&
        q->angle[0] == p->angle[0] && q->angle[1] == p->angle[1] &&
        q->ratio[0] == p->ratio[0] && q->ratio[1] == p->ratio[1]) return FRACTUS_STATUS_OK;

    fractus_honda_clear(cache);
    growth g = {.p=p, .progress=progress, .total=fractus_honda_segments(p), .seed=(uint32_t)p->seed};
    g.out = malloc(g.total*sizeof(branch));
    if (!g.out) return FRACTUS_STATUS_ERROR;
    if (!grow(&g,(vec){0},(vec){0,0,1},(vec){1,0,0},1,0,1)) {
        free(g.out);
        return FRACTUS_STATUS_CANCELLED;
    }
    cache->branches = g.out;
    cache->source = *p;
    vec c = combine(g.low,.5,g.high,.5);
    cache->centre[0] = c.x;
    cache->centre[1] = c.y;
    cache->centre[2] = c.z;
    double r2 = dot(c,c);
    for (uint32_t i = 0; i < g.count; ++i) {
        if (g.out[i].order >= cache->levels) cache->levels = g.out[i].order+1;
        vec delta = combine(g.out[i].b,1,c,-1);
        r2 = fmax(r2,dot(delta,delta));
    }
    cache->radius = sqrt(r2);
    return FRACTUS_STATUS_OK;
}

typedef struct {
    fractus_framebuffer *fb;
    vec centre, u, v, normal;
    double sx, sy;
    fractus_attractor_window window;
    float *depth;
    int leaf_shape, generations;
} camera;

static vec project(const camera *c, vec v)
{
    vec q = combine(v,1,c->centre,-1);
    return (vec){(dot(q,c->u)-c->window.xmin)*c->sx,
        (c->window.ymax-dot(q,c->v))*c->sy, dot(q,c->normal)};
}

/* Each of the 20 possible orders has its own hue and 12 lighting values. */
static void generation_palette(fractus_framebuffer *fb)
{
    fb->palette.entries[0] = (fractus_color_rgba8){14,19,32,255};
    for (int order = 0; order < 20; ++order) {
        double hue = (36+137.508*order)*rad;
        for (int i = 0; i < 12; ++i) {
            double light = .58+.038*i;
            fb->palette.entries[16+12*order+i] = (fractus_color_rgba8){
                (uint8_t)((157+96*cos(hue))*light),
                (uint8_t)((157+96*cos(hue-120*rad))*light),
                (uint8_t)((157+96*cos(hue+120*rad))*light),255};
        }
    }
    fb->palette_dirty = 1;
}

static void natural_palette(fractus_palette *out, int leaves, int palette)
{
    /* Background, bark, new shoots and two contrasting leaf colours. */
    static const fractus_color_rgba8 seasons[][5] = {
        [HONDA_SUMMER] = {{244,241,222,255},{100,55,30,255},{43,139,64,255},{53,122,47,255},{99,164,47,255}},
        [HONDA_SPRING] = {{244,249,230,255},{107,73,49,255},{118,176,49,255},{85,163,58,255},{175,202,58,255}},
        [HONDA_AUTUMN] = {{254,238,206,255},{96,50,33,255},{196,83,20,255},{183,49,21,255},{206,145,28,255}},
        [HONDA_WINTER] = {{222,232,245,255},{55,52,68,255},{78,120,153,255},{87,137,160,255},{153,184,207,255}}
    };
    const fractus_color_rgba8 *colors = seasons[palette];
    out->entries[0] = colors[0];
    for (int band = 0; band < 15; ++band) {
        int leaf = leaves && band >= 12;
        double t = leaf ? (band-12)/2.0 : fmax(0,(band-5)/9.0);
        fractus_color_rgba8 a = colors[leaf ? 3 : 1], b = colors[leaf ? 4 : 2];
        for (int i = 0; i < 16; ++i) {
            double light = .55+.045*i;
            out->entries[16+band*16+i] = (fractus_color_rgba8){
                (uint8_t)((a.r+(b.r-a.r)*t)*light), (uint8_t)((a.g+(b.g-a.g)*t)*light),
                (uint8_t)((a.b+(b.b-a.b)*t)*light),255};
        }
    }
}

void fractus_honda_update_seasons(fractus_framebuffer *fb, int leaves, double phase)
{
    static const int order[] = {HONDA_SPRING, HONDA_SUMMER, HONDA_AUTUMN, HONDA_WINTER};
    if (!fb || !(phase >= 0 && phase < 4)) return;
    int current = (int)phase;
    double t = phase - current;
    t = t*t*(3 - 2*t);
    fractus_palette next;
    natural_palette(&fb->palette, leaves, order[current]);
    natural_palette(&next, leaves, order[(current+1)%4]);
    for (unsigned i = 0; i < FRACTUS_PALETTE_SIZE; ++i) {
        if (i > 0 && i < 16) continue;
        fractus_color_rgba8 *a = &fb->palette.entries[i], b = next.entries[i];
        a->r = (uint8_t)lround(a->r + t*(b.r-a->r));
        a->g = (uint8_t)lround(a->g + t*(b.g-a->g));
        a->b = (uint8_t)lround(a->b + t*(b.b-a->b));
    }
    fb->palette_dirty = 1;
}

static uint8_t shade_index(const camera *c, int band, int shade)
{
    return (uint8_t)(c->generations ? 16+12*band+shade*11/15 : 16+16*band+shade);
}

/* Intersect each scanline with the branch's expanded centreline. Clamp
   before converting to pixels, including at deep zoom levels. */
static void stroke(camera *c, vec a, vec b, double radius, int band)
{
    double dx = b.x-a.x, dy = b.y-a.y, len2 = dx*dx+dy*dy;
    double w = c->fb->size.width-1, h = c->fb->size.height-1;
    double ymin = fmin(a.y,b.y)-radius, ymax = fmax(a.y,b.y)+radius;
    if (ymin > h || ymax < 0 || fmin(a.x,b.x)-radius > w || fmax(a.x,b.x)+radius < 0) return;
    for (int y = (int)ceil(fmax(0,ymin)); y <= fmin(h,ymax); ++y) {
        double x0 = a.x, x1 = b.x;
        if (fabs(dy) > radius) {
            x0 += dx*fmax(0,fmin(1,(y-radius-a.y)/dy));
            x1 = a.x+dx*fmax(0,fmin(1,(y+radius-a.y)/dy));
        }
        double left = fmin(x0,x1)-radius, right = fmax(x0,x1)+radius;
        if (left > w || right < 0) continue;
        for (int x = (int)ceil(fmax(0,left)); x <= fmin(w,right); ++x) {
            double t = len2 ? fmax(0,fmin(1,((x-a.x)*dx+(y-a.y)*dy)/len2)) : 0;
            double rx = x-a.x-t*dx, ry = y-a.y-t*dy;
            double r = fmax(.71,radius*(1-.2928932188*t));
            double d2 = rx*rx+ry*ry;
            if (d2 > r*r) continue;
            double nz = sqrt(fmax(0,1-d2/(r*r)));
            if (c->depth) {
                size_t k = (size_t)y*c->fb->size.width+x;
                double z = a.z+t*(b.z-a.z)+nz*r/c->sx;
                if (z < c->depth[k]) continue;
                c->depth[k] = (float)z;
            }
            int shade = (int)fmax(0,fmin(15,4+8*nz-5*(rx+ry)/r));
            c->fb->index_pixels[(size_t)y*c->fb->pitch_pixels+x] = shade_index(c,band,shade);
        }
    }
}

/* Project the blade and its midrib from the same local plane as the twig.
   The signed transverse coordinate shades the two sides of the fold. */
static void blade(camera *c, vec base, vec along, vec across, int band)
{
    vec a = project(c,base);
    vec u = combine(project(c,combine(base,1,along,1)),1,a,-1);
    vec v = combine(project(c,combine(base,1,across,1)),1,a,-1);
    double det = u.x*v.y-u.y*v.x;
    if (fabs(det) < .15) return;
    double left = a.x+fmin(0,u.x)-fabs(v.x), right = a.x+fmax(0,u.x)+fabs(v.x);
    double top = a.y+fmin(0,u.y)-fabs(v.y), bottom = a.y+fmax(0,u.y)+fabs(v.y);
    if (right < 0 || bottom < 0 || left >= c->fb->size.width || top >= c->fb->size.height) return;
    int xmax = (int)fmin(right,c->fb->size.width-1);
    int ymax = (int)fmin(bottom,c->fb->size.height-1);
    for (int y = (int)ceil(fmax(0,top)); y <= ymax; ++y) {
        for (int x = (int)ceil(fmax(0,left)); x <= xmax; ++x) {
            double t = ((x-a.x)*v.y-(y-a.y)*v.x)/det;
            if (t <= 0 || t >= 1) continue;
            double s = ((y-a.y)*u.x-(x-a.x)*u.y)/det;
            double profile = 4*t*(1-t);
            if (c->leaf_shape == HONDA_OVAL) profile = sqrt(profile);
            if (c->leaf_shape == HONDA_LOBED)
                profile *= .76-.24*cos(6*360*rad*t);
            if (fabs(s) > profile) continue;
            if (c->depth) {
                size_t k = (size_t)y*c->fb->size.width+x;
                double z = a.z+t*u.z+s*v.z;
                if (z < c->depth[k]) continue;
                c->depth[k] = (float)z;
            }
            int shade = fabs(s) < .05 ? 15 : (s > 0 ? 9 : 4)+(int)(5*t);
            c->fb->index_pixels[(size_t)y*c->fb->pitch_pixels+x] = shade_index(c,band,shade);
        }
    }
}

/* A short bare interval separates the last falling leaves from the first buds. */
static const double bud_start = 3.35;

int fractus_honda_foliage_changed(double previous, double phase)
{
    if (previous < 2 && phase < 2) return 0;
    if (previous >= 3 && previous <= bud_start && phase >= 3 && phase <= bud_start) return 0;
    return previous != phase;
}

static vec falling_tip(vec tip, double radius, double t, double offset, int sign)
{
    double sway = sin(12*t + offset) - sin(offset);
    tip.x += radius*(.12*t + sign*(.045*sway + .07*t));
    tip.y += radius*.055*t*cos(9*t + offset);
    tip.z -= fmax(tip.z, radius*.1)*t*(.35 + .65*t);
    return tip;
}

static void foliage(camera *c, const branch *b, double radius, double age, uint32_t index, double phase)
{
    vec axis = combine(b->b,1,b->a,-1);
    double length = sqrt(dot(axis,axis));
    if (length == 0) return;
    double fall = 0, offset = 0;
    if (phase >= 2) {
        /* Stable timing per twig, independent of camera, frame rate and zoom. */
        uint32_t hash = index*2654435761u;
        hash ^= hash >> 16;
        hash *= 2246822519u;
        double delay = (hash & 65535u)/65536.0;
        if (phase < 3) {
            fall = fmax(0,(phase-2-.56*delay)/.44);
            if (fall >= 1) return;
            offset = 2*180*rad*(hash >> 16)/65536.0;
            age *= fmin(1,(1-fall)*6);
        } else {
            double t = (phase-bud_start)/(4-bud_start);
            t = (t-.45*delay)/.55;
            if (t <= 0) return;
            t = fmin(1,t);
            age *= t*t*(3-2*t);
        }
    }
    double size = age*fmin(radius*.10,length*1.6);
    if (size*fmax(c->sx,c->sy) < 2) {
        /* A subpixel pair becomes a single bud. Stagger its appearance
           without changing the branch generator's random sequence. */
        if (age*256 > ((index*137u) & 255u)) {
            vec tip = project(c,fall > 0 ? falling_tip(b->b,radius,fall,offset,1) : b->b);
            stroke(c,tip,tip,.8,c->generations ? b->order : 12+(int)(index%3));
        }
        return;
    }
    axis = combine(axis,1/length,axis,0);
    vec side = {axis.z,0,-axis.x};
    if (c->depth) {
        vec ref = fabs(axis.z) < .9 ? (vec){0,0,1} : (vec){1,0,0};
        side = cross(axis,ref);
        side = combine(side,1/sqrt(dot(side,side)),side,0);
        double roll = (index%360)*rad;
        side = combine(side,cos(roll),cross(axis,side),sin(roll));
    }
    double width = size*(c->leaf_shape == HONDA_OVAL ? .35 : c->leaf_shape == HONDA_LOBED ? .44 : .24);
    for (int sign = -1; sign <= 1; sign += 2) {
        double turn = sign*age*.6;
        vec base = b->b;
        if (fall > 0) {
            base = falling_tip(base,radius,fall,offset,sign);
            turn += sign*(fall*4 + .7*(sin(13*fall+offset)-sin(offset)));
        }
        vec along = combine(axis,size*cos(turn),side,size*sin(turn));
        vec across = combine(side,width*cos(turn),axis,-width*sin(turn));
        blade(c,base,along,across,c->generations ? b->order : sign < 0 ? 12 : 14);
    }
}

fractus_status fractus_render_honda(fractus_framebuffer *fb, const fractus_honda_params *p,
    fractus_honda_cache *cache, const fractus_render_progress *progress, fractus_attractor_window *visible)
{
    if (!fb || !fb->initialized || !fb->index_pixels || fb->size.width < 2 || fb->size.height < 2 ||
        fb->pitch_pixels < fb->size.width || !cache || !fractus_honda_valid(p))
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    fractus_status status = generate(cache,p,progress);
    if (status != FRACTUS_STATUS_OK) return status;
    double w = fb->size.width-1, h = fb->size.height-1;
    int spatial = p->model >= HONDA_MONOPODIAL;
    camera c = {.fb=fb, .window=p->window, .u={1,0,0}, .v={0,0,1},
        .centre={cache->centre[0],cache->centre[1],cache->centre[2]}};
    if (!c.window.enabled) {
        double margin = fmax(p->width/1000.0,p->leaves ? .1 : 0);
        double scale = fmin(w,h)*.47/(cache->radius*(1+margin));
        c.window = (fractus_attractor_window){1,-w/(2*scale),w/(2*scale),-h/(2*scale),h/(2*scale)};
    }
    c.sx = w/(c.window.xmax-c.window.xmin);
    c.sy = h/(c.window.ymax-c.window.ymin);
    if (!isfinite(c.sx) || !isfinite(c.sy)) return FRACTUS_STATUS_INVALID_ARGUMENT;
    if (spatial) {
        double u[3],v[3];
        for (int i = 0; i < 3; ++i)
            fractus_flow_project_point_3d(i==0,i==1,i==2,p->rotation[0],p->rotation[1],p->rotation[2],&u[i],&v[i]);
        c.u = (vec){u[0],u[1],u[2]};
        c.v = (vec){v[0],v[1],v[2]};
        c.normal = cross(c.u,c.v);
        size_t n = (size_t)fb->size.width*fb->size.height;
        if (n > SIZE_MAX/sizeof(float)) return FRACTUS_STATUS_ERROR;
        c.depth = malloc(n*sizeof(float));
        if (!c.depth) return FRACTUS_STATUS_ERROR;
        for (size_t i = 0; i < n; ++i) c.depth[i] = -INFINITY;
    }
    c.leaf_shape = p->leaves;
    c.generations = p->palette == HONDA_GENERATIONS;
    if (c.generations) generation_palette(fb);
    else if (p->palette == HONDA_SEASONS) fractus_honda_update_seasons(fb,p->leaves,p->season_phase);
    else if (p->palette != HONDA_FRACTUS) {
        natural_palette(&fb->palette,p->leaves,p->palette);
        fb->palette_dirty = 1;
    }
    for (uint32_t y = 0; y < fb->size.height; ++y)
        memset(fb->index_pixels+(size_t)y*fb->pitch_pixels,0,fb->size.width);
    double radii[20];
    radii[0] = p->width*cache->radius*fmin(c.sx,c.sy)/1000;
    for (int i = 1; i < p->level; ++i) radii[i] = radii[i-1]/sqrt(2);
    uint32_t total = cache->branches[0].subtree;
    /* Preorder storage lets us skip descendants until their parent is complete. */
    double stage = p->growth*cache->levels*(p->leaves ? 1.25 : 1);
    double leaf_age = fmax(0,p->growth*5-4);
    double phase = p->palette == HONDA_SEASONS && p->growth == 1 ? p->season_phase : 0;
    if (phase >= 3 && phase <= bud_start) leaf_age = 0;
    uint32_t visited = 0;
    for (uint32_t i = 0; i < total; ++i) {
        if (!(visited++ % 1024) && fractus_render_progress_report(progress,total+i,2*total)) {
            status = FRACTUS_STATUS_CANCELLED;
            break;
        }
        branch b = cache->branches[i];
        double fraction = fmin(1,stage-b.order);
        if (fraction < 1) {
            i += b.subtree-1;
            if (fraction <= 0) continue;
            b.b = combine(b.a,1-fraction,b.b,fraction);
        }
        int band = p->level == 1 ? 0 : (p->leaves ? 9 : 14)*b.order/(p->level-1);
        if (c.generations) band = b.order;
        stroke(&c,project(&c,b.a),project(&c,b.b),fmax(.71,radii[b.order]*sqrt(fraction)),band);
        if (p->leaves && leaf_age > 0 && b.subtree == 1)
            foliage(&c,&b,cache->radius,leaf_age,i,phase);
    }
    free(c.depth);
    if (visible) *visible = c.window;
    fb->pixels_dirty = 1;
    return status;
}
