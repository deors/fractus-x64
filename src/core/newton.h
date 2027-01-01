#ifndef FRACTUS_NEWTON_H
#define FRACTUS_NEWTON_H
#include "core/attractors.h"

enum { NEWTON_BASINS, NEWTON_SPEED, NEWTON_ITERATIONS,
       NEWTON_ARGUMENT, NEWTON_MODULUS, NEWTON_ESCAPE, NEWTON_MODES };
enum { NEWTON_POWER, NEWTON_CUBIC, NEWTON_SEXTIC, NEWTON_OCTIC, NEWTON_COMPLEX,
       NEWTON_SINE, NEWTON_SINH, NEWTON_POWER_SINE,
       NEWTON_COSINE, NEWTON_COSH, NEWTON_TANGENT, NEWTON_EXP, NEWTON_MODELS };
static inline int fractus_newton_has_exponent(int model)
{
    return model == NEWTON_POWER || model == NEWTON_POWER_SINE;
}
static inline double fractus_newton_constant_limit(int model)
{
    return model == NEWTON_OCTIC ? 16 : 5;
}
static inline double fractus_newton_default_constant(int model)
{
    static const double defaults[NEWTON_MODELS] = {
        [NEWTON_POWER]=1, [NEWTON_CUBIC]=-2, [NEWTON_SEXTIC]=1, [NEWTON_OCTIC]=16,
        [NEWTON_COMPLEX]=-1, [NEWTON_POWER_SINE]=1, [NEWTON_EXP]=1
    };
    return defaults[model];
}
extern const char *const fractus_newton_equations[NEWTON_MODELS];
extern const int fractus_newton_degrees[NEWTON_MODELS];
enum { NEWTON_MAX_DEGREE = 12 };
typedef struct fractus_newton_params {
    int32_t mode, degree, iterations, precision;
    fractus_attractor_window window;
    int32_t model;
    double a_real, a_imag;
    double escape_radius;
    double c_real, c_imag;
} fractus_newton_params;

int fractus_newton_valid(const fractus_newton_params *p);
fractus_status fractus_render_newton(fractus_framebuffer *fb, const fractus_newton_params *p,
    const fractus_render_progress *progress);
#endif
