#ifndef FRACTUS_FERNS_H
#define FRACTUS_FERNS_H
#include "core/attractors.h"

/* Persisted model ids are independent of the order in the selector. */
enum { FERN_BARNSLEY, FERN_CYCLOSORUS, FERN_MODIFIED, FERN_CULCITA, FERN_FISHBONE, FERN_COUNT };
extern const char *const fractus_fern_names[FERN_COUNT];
extern const char *const fractus_fern_sources[FERN_COUNT];
const char *fractus_fern_credit(int model);
enum { FERN_NATURAL, FERN_MAPS, FERN_FRACTUS, FERN_DEPTH, FERN_PALETTES };

typedef struct fractus_affine_map {
    double a,b,c,d,e,f;
    unsigned weight;
} fractus_affine_map;

typedef struct fractus_fern_params {
    int32_t model, exponent, seed, bend, width_percent, palette, angle;
    fractus_attractor_window window;
} fractus_fern_params;

extern const fractus_affine_map fractus_fern_maps[FERN_COUNT][4];
void fractus_fern_transforms(const fractus_fern_params *p, fractus_affine_map maps[4]);
fractus_fern_params fractus_fern_preset(int model);
uint64_t fractus_fern_points(int exponent);
int fractus_fern_valid(const fractus_fern_params *p);
fractus_status fractus_render_fern(fractus_framebuffer *fb, const fractus_fern_params *p,
    const fractus_render_progress *progress, fractus_attractor_window *visible);
#endif
