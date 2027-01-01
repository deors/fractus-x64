#include "core/newton.h"
#include <math.h>

typedef struct { double x, y; } point;

const char *const fractus_newton_equations[NEWTON_MODELS] = {
    "z^n-1", "z^3-2z+2", "z^6+z^3-1", "z^8+15z^4-16", "z^5-3iz^3-(5+2i)z^2+3z+1"
};
const int fractus_newton_degrees[NEWTON_MODELS] = {0,3,6,8,5};

/* Ascending powers. Evaluate the polynomial and its derivative together by Horner's rule. */
static const point coefficients[NEWTON_MODELS][NEWTON_MAX_DEGREE+1] = {
    [NEWTON_CUBIC] = {{2,0},{-2,0},{0,0},{1,0}},
    [NEWTON_SEXTIC] = {{-1,0},[3]={1,0},[6]={1,0}},
    [NEWTON_OCTIC] = {{-16,0},[4]={15,0},[8]={1,0}},
    [NEWTON_COMPLEX] = {{1,0},{3,0},{-5,-2},{0,-3},{0,0},{1,0}}
};

/* Precomputed roots in increasing argument [0,2pi), independent of zoom and sampling. */
static const point fixed_roots[NEWTON_MODELS][NEWTON_MAX_DEGREE] = {
    [NEWTON_CUBIC] = {
        {0.8846461771193157,0.5897428050222054},
        {-1.7692923542386314,0},
        {0.8846461771193157,-0.5897428050222054}
    },
    [NEWTON_SEXTIC] = {
        {0.8517996420792429,0},
        {0.5869924983526643,1.0167008308086052},
        {-0.42589982103962143,0.7376801289751167},
        {-1.1739849967053284,0},
        {-0.42589982103962143,-0.7376801289751167},
        {0.5869924983526643,-1.0167008308086052}
    },
    [NEWTON_OCTIC] = {
        {1,0},
        {1.414213562373095,1.4142135623730951},
        {0,1},
        {-1.4142135623730951,1.414213562373095},
        {-1,0},
        {-1.414213562373095,-1.4142135623730951},
        {0,-1},
        {1.4142135623730951,-1.414213562373095}
    },
    [NEWTON_COMPLEX] = {
        {1.7783439496913942,0.9634370563582824},
        {-0.8248532574408839,1.1735287878155372},
        {-0.23744022034110515,0.013472889556552237},
        {-1.2899184048962287,-1.8735695982292146},
        {0.5738679329868236,-0.2768691355011572}
    }
};

int fractus_newton_valid(const fractus_newton_params *p)
{
    return p && (unsigned)p->mode < NEWTON_MODES && (unsigned)p->model < NEWTON_MODELS &&
        p->degree >= 2 && p->degree <= NEWTON_MAX_DEGREE &&
        (p->model == NEWTON_POWER || p->degree == fractus_newton_degrees[p->model]) &&
        fabs(p->a_real) <= 5 && fabs(p->a_imag) <= 5 &&
        p->iterations >= 1 && p->iterations <= 1000 &&
        p->precision >= 3 && p->precision <= 12 &&
        (p->mode != NEWTON_ESCAPE || (p->escape_radius >= .1 && p->escape_radius <= 1000)) &&
        p->window.enabled && fractus_attractor_window_valid(&p->window);
}

static inline point multiply(point a, point b)
{
    return (point){a.x*b.x-a.y*b.y, a.x*b.y+a.y*b.x};
}

static inline double norm2(point a)
{
    return a.x*a.x+a.y*a.y;
}

static inline point difference(point a, point b)
{
    return (point){a.x-b.x,a.y-b.y};
}

static int nearest_root(point z, const point *roots, int degree)
{
    int best = 0;
    double distance = norm2(difference(z,roots[0]));
    for (int k = 1; k < degree; ++k) {
        double d = norm2(difference(z,roots[k]));
        if (d < distance) {
            best = k;
            distance = d;
        }
    }
    return best;
}

/* Return the step at which the requested condition holds, or -1 for background. */
static int iterate(point *z, const fractus_newton_params *p, double epsilon2)
{
    const int n = p->degree;
    const point *c = coefficients[p->model];
    const int final = p->mode == NEWTON_ARGUMENT || p->mode == NEWTON_MODULUS;
    const int convergence = p->mode <= NEWTON_ITERATIONS;
    const double radius2 = p->escape_radius*p->escape_radius;
    int checkpoint_step = 0;
    point checkpoint = *z;
    for (int i = 0; i <= p->iterations; ++i) {
        if (!isfinite(z->x) || !isfinite(z->y)) return -1;
        if (final && i == p->iterations) return i;
        if (p->mode == NEWTON_ESCAPE && norm2(*z) > radius2) return i;
        if (!convergence && i == p->iterations) return -1;
        point correction;
        if (p->model == NEWTON_POWER) {
            /* f/f' = (z - (1/z)^(n-1))/n. */
            double norm = norm2(*z);
            if (!(norm > 0) || !isfinite(norm)) break;
            point inv = {z->x/norm,-z->y/norm}, power = inv;
            for (int j = 2; j < n; ++j) power = multiply(power,inv);
            point delta = difference(*z,power);
            if (convergence && norm > .5 && norm < 2 && norm2(delta) <= epsilon2*norm2(power)) return i;
            correction = (point){delta.x/n,delta.y/n};
        } else {
            point f = c[n], derivative = {0,0};
            for (int j = n-1; j >= 0; --j) {
                derivative = multiply(derivative,*z);
                derivative.x += f.x;
                derivative.y += f.y;
                f = multiply(f,*z);
                f.x += c[j].x;
                f.y += c[j].y;
            }
            if (convergence && norm2(f) <= epsilon2) return i;
            double den = norm2(derivative);
            if (!(den > 0) || !isfinite(den)) break;
            correction = multiply(f,(point){derivative.x/den,-derivative.y/den});
        }
        if (i == p->iterations) break;
        *z = difference(*z,multiply((point){p->a_real,p->a_imag},correction));
        /* Compare exact iterates with a checkpoint renewed at powers of two. */
        if (z->x == checkpoint.x && z->y == checkpoint.y) {
            if (!final) break;
            /* Skip whole cycles only, preserving the phase at the requested step. */
            int period = i+1-checkpoint_step;
            i += ((p->iterations-i-1)/period)*period;
        }
        if ((i & (i+1)) == 0) {
            checkpoint = *z;
            checkpoint_step = i+1;
        }
    }
    return -1;
}

static uint8_t final_color(point z, int mode)
{
    double turns;
    if (mode == NEWTON_ARGUMENT) {
        if (z.x == 0 && z.y == 0) return 255;
        turns = atan2(z.y,z.x)/6.283185307179586;
    } else {
        /* Repeat the palette whenever 1 + |z| quadruples. */
        turns = log1p(hypot(z.x,z.y))/log(4.);
    }
    if (!isfinite(turns)) return 255;
    return (uint8_t)fmin(254,255*(turns-floor(turns)));
}

fractus_status fractus_render_newton(fractus_framebuffer *fb, const fractus_newton_params *p,
    const fractus_render_progress *progress)
{
    if (!fb || !fb->initialized || !fb->index_pixels || fb->size.width < 2 || fb->size.height < 2 ||
        fb->pitch_pixels < fb->size.width || !fractus_newton_valid(p)) return FRACTUS_STATUS_INVALID_ARGUMENT;
    point powers[NEWTON_MAX_DEGREE];
    const point *roots = p->model == NEWTON_POWER ? powers : fixed_roots[p->model];
    const int stride = FRACTUS_PALETTE_SIZE/p->degree;
    if (p->model == NEWTON_POWER) {
        for (int k = 0; k < p->degree; ++k) {
            double angle = 6.283185307179586*k/p->degree;
            powers[k] = (point){cos(angle),sin(angle)};
        }
    }
    /* Leave index 255 for unconfirmed points, even when the degree divides 256. */
    const int last = stride-1-(stride*p->degree == FRACTUS_PALETTE_SIZE);
    uint8_t shade[1001] = {0};
    if (p->mode == NEWTON_SPEED)
        for (int i = 1; i <= p->iterations; ++i)
            shade[i] = (uint8_t)round(last*(.075*i)/(1+.075*i));
    if (p->mode == NEWTON_ESCAPE) {
        double scale = 254/log1p(p->iterations);
        for (int i = 1; i <= p->iterations; ++i)
            shade[i] = (uint8_t)round(scale*log1p(i));
    }
    double epsilon2 = pow(10.,-2*p->precision);
    const fractus_attractor_window *w = &p->window;
    double dx = (w->xmax-w->xmin)/(fb->size.width-1);
    double dy = (w->ymax-w->ymin)/(fb->size.height-1);
    for (uint32_t row = 0; row < fb->size.height; ++row) {
        if (fractus_render_progress_report(progress,row,fb->size.height)) return FRACTUS_STATUS_CANCELLED;
        uint8_t *pixels = fb->index_pixels+(size_t)row*fb->pitch_pixels;
        double y = w->ymax-row*dy;
        for (uint32_t col = 0; col < fb->size.width; ++col) {
            point z = {w->xmin+col*dx,y};
            int steps = iterate(&z,p,epsilon2);
            if (steps < 0) pixels[col] = 255;
            else if (p->mode == NEWTON_ARGUMENT || p->mode == NEWTON_MODULUS)
                pixels[col] = final_color(z,p->mode);
            else if (p->mode == NEWTON_ESCAPE) pixels[col] = shade[steps];
            else if (p->mode == NEWTON_ITERATIONS) pixels[col] = (uint8_t)(steps % 255);
            else pixels[col] = (uint8_t)(nearest_root(z,roots,p->degree)*stride+shade[steps]);
        }
    }
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}
