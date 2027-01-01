#ifndef FRACTUS_HONDA_H
#define FRACTUS_HONDA_H
#include "core/attractors.h"

enum { HONDA_SYMMETRIC, HONDA_ASYMMETRIC, HONDA_SHRUB, HONDA_MONOPODIAL,
       HONDA_SYMPODIAL, HONDA_BUSH, HONDA_COUNT };
enum { HONDA_FRACTUS, HONDA_SUMMER, HONDA_SPRING, HONDA_AUTUMN, HONDA_WINTER,
       HONDA_GENERATIONS, HONDA_SEASONS, HONDA_PALETTE_COUNT };
enum { HONDA_BARE, HONDA_LANCEOLATE, HONDA_OVAL, HONDA_LOBED, HONDA_LEAF_COUNT };

typedef struct fractus_honda_params {
    int32_t model, level, width, variation, seed, palette;
    double ratio[2], angle[2], divergence, rotation[3];
    fractus_attractor_window window;
    int32_t leaves;
    double growth; /* 0 = germination, 1 = complete tree */
    fractus_flow_projection projection;
    double season_phase; /* [0,4): spring, summer, autumn, winter */
    int32_t branching, termination; /* percentages, branching conditional on survival */
} fractus_honda_params;

typedef struct fractus_honda_cache {
    struct honda_branch *branches;
    fractus_honda_params source;
    double centre[3], radius;
    int levels;
} fractus_honda_cache;

fractus_honda_params fractus_honda_preset(int model);
int fractus_honda_valid(const fractus_honda_params *p);
uint32_t fractus_honda_segments(const fractus_honda_params *p);
double fractus_honda_dimension(const fractus_honda_params *p);
int fractus_honda_foliage_changed(double previous, double phase);
void fractus_honda_update_seasons(fractus_framebuffer *fb, int leaves, double phase);
void fractus_honda_clear(fractus_honda_cache *cache);
fractus_status fractus_render_honda(fractus_framebuffer *fb, const fractus_honda_params *p,
    fractus_honda_cache *cache, const fractus_render_progress *progress, fractus_attractor_window *visible);
#endif
