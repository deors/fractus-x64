#include "core/julia_animation.h"

#include <math.h>
#include <stddef.h>

fractus_status fractus_julia_sample_path(
    fractus_julia_path path, const fractus_julia_animation *a, uint32_t frame, uint32_t count,
    double *real, double *imag)
{
    if ((unsigned)path >= FRACTUS_JULIA_PATH_COUNT || !a || !real || !imag || count < 2u || frame >= count) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }
    const int16_t *v = a->values;
    const double scale = FRACTUS_ANIMATION_SCALE;
    /* Closed loops omit the duplicate endpoint. A single pass includes it. */
    int closed = path != FRACTUS_JULIA_LINEAR || a->ping_pong;
    double t = (double)frame / (a->repeat && closed ? count : count - 1u);
    if (path == FRACTUS_JULIA_LINEAR) {
        if (a->ping_pong) {
            uint32_t middle = count / 2u;
            uint32_t end = a->repeat ? count : count - 1u;
            t = frame <= middle ? (double)frame / middle : (double)(end - frame) / (end - middle);
        }
        if (a->reverse) {
            t = 1.0 - t;
        }
        *real = (v[FRACTUS_START_REAL] + t * (v[FRACTUS_END_REAL] - v[FRACTUS_START_REAL])) / scale;
        *imag = (v[FRACTUS_START_IMAG] + t * (v[FRACTUS_END_IMAG] - v[FRACTUS_START_IMAG])) / scale;
    } else {
        int circle = path == FRACTUS_JULIA_CIRCULAR;
        double angle = (a->reverse ? -1.0 : 1.0) * 6.283185307179586 * t;
        *real = (v[FRACTUS_CENTER_REAL] + v[circle ? FRACTUS_CIRCLE_RADIUS : FRACTUS_RADIUS_X] * cos(angle)) / scale;
        *imag = (v[FRACTUS_CENTER_IMAG] + v[circle ? FRACTUS_CIRCLE_RADIUS : FRACTUS_RADIUS_Y] * sin(angle)) / scale;
    }
    return FRACTUS_STATUS_OK;
}
