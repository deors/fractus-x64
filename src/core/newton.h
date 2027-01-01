#ifndef FRACTUS_NEWTON_H
#define FRACTUS_NEWTON_H
#include "core/attractors.h"

enum { NEWTON_BASINS, NEWTON_SPEED, NEWTON_ITERATIONS,
       NEWTON_ARGUMENT, NEWTON_MODULUS, NEWTON_ESCAPE, NEWTON_MODES };
enum { NEWTON_POWER, NEWTON_CUBIC, NEWTON_SEXTIC, NEWTON_OCTIC, NEWTON_COMPLEX, NEWTON_MODELS };
extern const char *const fractus_newton_equations[NEWTON_MODELS];
extern const int fractus_newton_degrees[NEWTON_MODELS];
enum { NEWTON_MAX_DEGREE = 12 };
typedef struct fractus_newton_params {
    int32_t mode, degree, iterations, precision;
    fractus_attractor_window window;
    int32_t model;
    double a_real, a_imag;
    double escape_radius;
} fractus_newton_params;

int fractus_newton_valid(const fractus_newton_params *p);
fractus_status fractus_render_newton(fractus_framebuffer *fb, const fractus_newton_params *p,
    const fractus_render_progress *progress);
#endif
