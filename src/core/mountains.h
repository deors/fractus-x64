#ifndef FRACTUS_MOUNTAINS_H
#define FRACTUS_MOUNTAINS_H
#include "core/attractors.h"

enum { FRACTUS_TERRAIN_MAP, FRACTUS_TERRAIN_WIRE, FRACTUS_TERRAIN_SOLID, FRACTUS_TERRAIN_LIT };

typedef struct fractus_mountain_params {
    int32_t seed, level, sea, snow, mode, natural;
    double roughness, height, angles[3];
    fractus_attractor_window window;
    fractus_flow_projection projection;
} fractus_mountain_params;

typedef struct fractus_terrain {
    float *heights;
    int seed, level;
    double roughness;
} fractus_terrain;

int fractus_mountain_valid(const fractus_mountain_params *p);
void fractus_terrain_clear(fractus_terrain *terrain);
fractus_status fractus_render_mountains(fractus_framebuffer *fb, const fractus_mountain_params *p,
    fractus_terrain *terrain, int preview, const fractus_render_progress *progress, fractus_attractor_window *visible);
#endif
