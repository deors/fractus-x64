#include "core/newton.h"
#include <math.h>

typedef struct { double x, y; } point;

const char *const fractus_newton_equations[NEWTON_MODELS] = {
    "z^n-c", "z^3-2z-c", "z^6+z^3-c", "z^8+15z^4-c", "z^5-3iz^3-(5+2i)z^2+3z-c",
    "sin(z)-c", "sinh(z)-c", "z^n*sin(z)-c", "cos(z)-c", "cosh(z)-c", "tan(z)-c", "exp(z)-c"
};
const int fractus_newton_degrees[NEWTON_MODELS] = {0,3,6,8,5};
static const double pi = 3.14159265358979323846;
enum { PERIODIC_BANDS = 16 };

/* Ascending powers. Evaluate the polynomial and its derivative together by Horner's rule. */
static const point coefficients[NEWTON_MODELS][NEWTON_MAX_DEGREE+1] = {
    [NEWTON_CUBIC] = {[1]={-2,0},{0,0},{1,0}},
    [NEWTON_SEXTIC] = {[3]={1,0},[6]={1,0}},
    [NEWTON_OCTIC] = {[4]={15,0},[8]={1,0}},
    [NEWTON_COMPLEX] = {[1]={3,0},{-5,-2},{0,-3},{0,0},{1,0}}
};

int fractus_newton_valid(const fractus_newton_params *p)
{
    return p && (unsigned)p->mode < NEWTON_MODES && (unsigned)p->model < NEWTON_MODELS &&
        (fractus_newton_has_exponent(p->model) ? p->degree >= 2 && p->degree <= NEWTON_MAX_DEGREE
            : p->degree == fractus_newton_degrees[p->model]) &&
        fabs(p->c_real) <= fractus_newton_constant_limit(p->model) &&
        fabs(p->c_imag) <= fractus_newton_constant_limit(p->model) &&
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

static double root_angle(point z)
{
    if (!z.x && !z.y) return 0;
    double angle = atan2(z.y,z.x);
    return angle < 0 ? angle+2*pi : angle;
}

static void power_roots(point c, int n, point *roots)
{
    double phase = root_angle(c);
    double radius = pow(hypot(c.x,c.y),1.0/n);
    for (int k = 0; k < n; ++k) {
        double angle = (phase+2*pi*k)/n;
        roots[k] = (point){radius*cos(angle),radius*sin(angle)};
    }
}

/* Compute the palette order once per drawing, independently of the visible window. */
static int polynomial_roots(const fractus_newton_params *p, point *roots)
{
    int n = p->degree;
    point c = {p->c_real,p->c_imag};
    if (p->model == NEWTON_POWER) {
        power_roots(c,n,roots);
        return 1;
    }
    const point *coeff = coefficients[p->model];
    if (p->model == NEWTON_SEXTIC || p->model == NEWTON_OCTIC) {
        /* u = z^(n/2) satisfies u^2 + 2b u = c, including repeated roots. */
        int m = n/2;
        double b = coeff[m].x/2;
        double x = b*b+c.x;
        double r = hypot(x,c.y);
        double re = sqrt((r+fabs(x))/2);
        double im = re ? c.y/(2*re) : 0;
        point d = x >= 0 ? (point){re,im} : (point){fabs(im),copysign(re,c.y)};
        power_roots((point){-b+d.x,d.y},m,roots);
        power_roots((point){-b-d.x,-d.y},m,roots+m);
    } else {
        /* Durand-Kerner for the cubic and the complex quintic. */
        for (int j = 0; j < n; ++j) {
            double angle = 2*pi*(j+.25)/n;
            roots[j] = (point){4*cos(angle),4*sin(angle)};
        }
        for (int pass = 0; pass < 128; ++pass) {
            double largest = 0;
            for (int j = 0; j < n; ++j) {
                point z = roots[j], f = coeff[n], den = {1,0};
                for (int k = n-1; k >= 0; --k) {
                    f = multiply(f,z);
                    f.x += coeff[k].x;
                    f.y += coeff[k].y;
                    if (k != j) den = multiply(den,difference(z,roots[k]));
                }
                double r = norm2(den);
                if (!(r > 0) || !isfinite(r)) return 0;
                point step = multiply(difference(f,c),(point){den.x/r,-den.y/r});
                roots[j] = difference(z,step);
                largest = fmax(largest,norm2(step));
            }
            if (largest < 1e-26) break;
            if (pass == 127) return 0;
        }
    }
    for (int j = 0; j < n; ++j) {
        point z = roots[j];
        if (fabs(z.y) < 1e-13) z.y = 0;
        if (fabs(z.x) < 1e-13) z.x = 0;
        int k = j;
        while (k && root_angle(z) < root_angle(roots[k-1])) {
            roots[k] = roots[k-1];
            --k;
        }
        roots[k] = z;
    }
    return 1;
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

/* sin(z)/cos(z) and the half-angle form remove the 0/0 at double roots.
   Return 1 at convergence, 0 for an update, -1 at a pole. */
static int periodic_step(point z, int double_root, double epsilon2, point *correction)
{
    double x = double_root ? (z.x-pi/2)/2 : z.x;
    double y = double_root ? z.y/2 : z.y;
    point tangent;
    if (fabs(y) > 20) {
        tangent = (point){0,copysign(1.,y)};
    } else {
        double s = sin(x), c = cos(x), sh = sinh(y);
        double r = s*s+sh*sh;
        double residual2 = double_root ? 4*r*r : r;
        if (residual2 <= epsilon2) return 1;
        double den = c*c+sh*sh;
        if (den < 1e-30) return -1;
        tangent = (point){s*c/den,sh*cosh(y)/den};
    }
    *correction = tangent;
    return 0;
}

static int function_step(point z, int model, point c, double epsilon2, point *correction)
{
    if (model == NEWTON_EXP) {
        /* exp(z) never vanishes. Evaluate the quotient without forming exp(z). */
        *correction = (point){1,0};
        if (!c.x && !c.y) return 0;
        double scale = exp(-z.x);
        point inv = {scale*cos(z.y),-scale*sin(z.y)};
        *correction = difference(*correction,multiply(c,inv));
        return isfinite(scale) && scale < 1e150 && norm2(*correction) <= epsilon2*scale*scale;
    }
    if (model == NEWTON_TANGENT) {
        if (fabs(z.y) < 1e-15 && fabs(cos(z.x)) < 1e-15) return -1;
        if (!c.x && fabs(c.y) == 1) {
            /* The omitted values +/-i need a cancellation-free quotient. */
            double k = exp(2*c.y*z.y);
            *correction = (point){-.5*k*sin(2*z.x),-.5*c.y*(1+k*cos(2*z.x))};
            return 0;
        }
        if (fabs(z.y) > 350) return -1;
        double s = sin(z.x), co = cos(z.x), sh = sinh(z.y), ch = cosh(z.y);
        point cosine = {co*ch,-s*sh};
        point f = difference((point){s*ch,co*sh},multiply(c,cosine));
        if (norm2(f) <= epsilon2*norm2(cosine)) return 1;
        *correction = multiply(f,cosine);
        return 0;
    }
    /* sin(iz) = i sinh(z), cosh(z) = cos(iz), cos(w) = sin(w + pi/2). */
    int rotated = model == NEWTON_COSH || model == NEWTON_SINH;
    int sine = model == NEWTON_SINE || model == NEWTON_SINH;
    if (model == NEWTON_SINH) c = (point){-c.y,c.x};
    point w = rotated ? (point){-z.y,z.x} : z;
    if (sine && !c.x && !c.y) {
        int result = periodic_step(w,0,epsilon2,correction);
        if (result) return result;
    } else if (!c.y && fabs(c.x) == 1) {
        if (!sine) w.x += pi/2;
        if (c.x < 0) w.x += pi;
        int result = periodic_step(w,1,epsilon2,correction);
        if (result) return result;
    } else {
        double s = sin(w.x), co = cos(w.x), t = tanh(w.y);
        if (!sine) {
            double original_sine = s;
            s = co;
            co = -original_sine;
        }
        double scale = fabs(w.y) > 700 ? 0 : 1/cosh(w.y);
        point f = {s-c.x*scale,co*t-c.y*scale}, derivative = {co,-s*t};
        if (scale > 0 && norm2(f) <= epsilon2*scale*scale) return 1;
        double den = norm2(derivative);
        if (den < 1e-30) return -1;
        *correction = multiply(f,(point){derivative.x/den,-derivative.y/den});
    }
    if (rotated) *correction = (point){correction->y,-correction->x};
    return 0;
}

/* Divide f and f' by cosh(y) to avoid overflow far from the real axis. */
static int power_sine_step(point z, int n, point constant, double epsilon2, point *correction)
{
    double s = sin(z.x), c = cos(z.x), t = tanh(z.y);
    double scale = fabs(z.y) > 700 ? 0 : 1/cosh(z.y);
    point sine = {s,c*t}, cosine = {c,-s*t};
    point f, derivative;
    double r = norm2(z);
    if (!r && !constant.x && !constant.y) {
        *correction = z;
        return epsilon2 >= 0;
    }
    if (r > 4) {
        /* Also divide by z^n, keeping the correction bounded for large powers. */
        point inv = {z.x/r,-z.y/r}, factor = {scale,0};
        for (int i = 0; i < n; ++i) factor = multiply(factor,inv);
        f = difference(sine,multiply(factor,constant));
        if (epsilon2 >= 0 && scale > 0 && norm2(f) <= epsilon2*norm2(factor)) return 1;
        point b = multiply(sine,inv);
        derivative = (point){cosine.x+n*b.x,cosine.y+n*b.y};
    } else {
        point power = {1,0};
        for (int i = 1; i < n; ++i) power = multiply(power,z);
        point a = multiply(power,sine), b = multiply(power,z);
        f = multiply(a,z);
        f.x -= scale*constant.x;
        f.y -= scale*constant.y;
        if (norm2(f) <= epsilon2*scale*scale) return 1;
        derivative = multiply(b,cosine);
        derivative.x += n*a.x;
        derivative.y += n*a.y;
    }
    double den = norm2(derivative);
    if (!(den > 0)) return -1;
    *correction = multiply(f,(point){derivative.x/den,-derivative.y/den});
    return 0;
}

/* Absolute root identifiers keep the same bands across zooms and pans. */
static int periodic_band(point z, const fractus_newton_params *p)
{
    double k;
    if (p->model == NEWTON_EXP) k = round((z.y-atan2(p->c_imag,p->c_real))/(2*pi));
    else if (p->model == NEWTON_TANGENT) {
        double offset = .5*atan2(2*p->c_real,1-p->c_real*p->c_real-p->c_imag*p->c_imag);
        k = round((z.x-offset)/pi);
    } else if (p->model == NEWTON_POWER_SINE) {
        int count = p->degree+1;
        if (!p->c_real && !p->c_imag) k = round(z.x/pi);
        else if (norm2(z) < 4) {
            int sector = (int)round((atan2(z.y,z.x)*count-atan2(p->c_imag,p->c_real))/(2*pi));
            k = (sector+count)%count;
        } else {
            k = round(z.x/pi);
            if (k > 0) k += count-1;
        }
    } else {
        int hyperbolic = p->model == NEWTON_COSH || p->model == NEWTON_SINH;
        double x = hyperbolic ? z.y : z.x;
        double y = hyperbolic ? z.x : z.y;
        /* Along the imaginary axis sinh(iy) = i sin(y). */
        double real = p->model == NEWTON_SINH ? p->c_imag : p->c_real;
        double imag = p->model == NEWTON_SINH ? p->c_real : p->c_imag;
        double origin = p->model == NEWTON_SINE || p->model == NEWTON_SINH ? pi/2 : 0;
        if (!imag && fabs(real) >= 1) {
            if (real < 0) origin += pi;
            k = round((x-origin)/(2*pi));
            if (fabs(real) > 1) k = 2*k+(y < 0);
        } else k = floor((x-origin)/pi)+1;
    }
    int band = (int)fmod(k,PERIODIC_BANDS);
    return ((band+PERIODIC_BANDS)*5)%PERIODIC_BANDS;
}

/* Return the step at which the requested condition holds, or -1 for background. */
static int iterate(point *z, const fractus_newton_params *p, double epsilon2)
{
    const int n = p->degree;
    const point *c = coefficients[p->model];
    const point constant = {p->c_real,p->c_imag};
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
            /* f/f' = (z - c/z^(n-1))/n. At c=0 the quotient extends to z=0. */
            double norm = norm2(*z);
            if (!isfinite(norm)) break;
            point delta = *z;
            if (constant.x == 0 && constant.y == 0) {
                if (convergence && pow(norm,n) <= epsilon2) return i;
            } else {
                if (norm == 0) {
                    if (convergence && norm2(constant) <= epsilon2) return i;
                    break;
                }
                point inv = {z->x/norm,-z->y/norm}, power = inv;
                for (int j = 2; j < n; ++j) power = multiply(power,inv);
                delta = difference(*z,multiply(constant,power));
                if (convergence && isfinite(norm2(power)) && norm2(delta) <= epsilon2*norm2(power)) return i;
            }
            correction = (point){delta.x/n,delta.y/n};
        } else if (p->model >= NEWTON_SINE) {
            double threshold = convergence ? epsilon2 : -1;
            int result = p->model == NEWTON_POWER_SINE ?
                power_sine_step(*z,n,constant,threshold,&correction) :
                function_step(*z,p->model,constant,threshold,&correction);
            if (result > 0) return i;
            if (result < 0) break;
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
            f = difference(f,constant);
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
    point roots[NEWTON_MAX_DEGREE];
    if (p->model < NEWTON_SINE && p->mode <= NEWTON_SPEED && !polynomial_roots(p,roots))
        return FRACTUS_STATUS_ERROR;
    const int bands = p->model >= NEWTON_SINE ? PERIODIC_BANDS : p->degree;
    const int stride = FRACTUS_PALETTE_SIZE/bands;
    /* Leave index 255 for unconfirmed points, even when the degree divides 256. */
    const int last = stride-1-(stride*bands == FRACTUS_PALETTE_SIZE);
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
            else {
                int band = p->model >= NEWTON_SINE ? periodic_band(z,p) : nearest_root(z,roots,p->degree);
                pixels[col] = (uint8_t)(band*stride+shade[steps]);
            }
        }
    }
    fb->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}
