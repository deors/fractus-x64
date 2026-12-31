#ifndef FRACTUS_HONDA_H
#define FRACTUS_HONDA_H
#include "core/attractors.h"

enum { HONDA_SYMMETRIC, HONDA_ASYMMETRIC, HONDA_SHRUB, HONDA_MONOPODIAL,
       HONDA_SYMPODIAL, HONDA_BUSH, HONDA_COUNT };

typedef struct fractus_honda_params {
    int32_t model, level, width, variation, seed, natural;
    double ratio[2], angle[2], divergence, rotation[3];
    fractus_attractor_window window;
    int32_t leaves;
    double growth; /* 0 = germination, 1 = complete tree */
} fractus_honda_params;

typedef struct fractus_honda_cache {
    struct honda_branch *branches;
    fractus_honda_params source;
    double centre[3], radius;
} fractus_honda_cache;

fractus_honda_params fractus_honda_preset(int model);
int fractus_honda_valid(const fractus_honda_params *p);
void fractus_honda_clear(fractus_honda_cache *cache);
fractus_status fractus_render_honda(fractus_framebuffer *fb, const fractus_honda_params *p,
    fractus_honda_cache *cache, const fractus_render_progress *progress, fractus_attractor_window *visible);
#endif
