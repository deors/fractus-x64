#include "app/julia_playback.h"

#include <math.h>

static void sample(const fractus_julia_animation *a, uint32_t frame, uint32_t count,
                   double *real, double *imag)
{
    const int16_t *v = a->values;
    const double scale = FRACTUS_ANIMATION_SCALE;
    /* Closed loops omit the duplicate endpoint. A single pass includes it. */
    int closed = a->path != FRACTUS_JULIA_LINEAR || a->ping_pong;
    double t = (double)frame / (a->repeat && closed ? count : count - 1u);
    if (a->path == FRACTUS_JULIA_LINEAR) {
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
        int circle = a->path == FRACTUS_JULIA_CIRCULAR;
        double angle = (a->reverse ? -1.0 : 1.0) * 6.283185307179586 * t;
        *real = (v[FRACTUS_CENTER_REAL] + v[circle ? FRACTUS_CIRCLE_RADIUS : FRACTUS_RADIUS_X] * cos(angle)) / scale;
        *imag = (v[FRACTUS_CENTER_IMAG] + v[circle ? FRACTUS_CIRCLE_RADIUS : FRACTUS_RADIUS_Y] * sin(angle)) / scale;
    }
}

void fractus_app_update_julia_playback(fractus_app_state *state)
{
    fractus_julia_playback *p = &state->playback;
    const fractus_julia_animation *a = &state->config.julia_animation;
    uint32_t count = (uint32_t)a->seconds * FRACTUS_JULIA_FPS;
    if (count < 2u || (state->view != FRACTUS_APP_VIEW_JULIA && state->view != FRACTUS_APP_VIEW_JULIA_DEM)) {
        return;
    }
    if (state->ui.key_press_pending && !state->ui.key_press_repeat && state->ui.key_pressed == ' ') {
        p->paused = !p->paused;
    }
    if (state->drawing_presented_once) {
        if (p->paused || p->finished) {
            return;
        }
        p->frame = (p->frame + 1u) % count;
    }
    p->finished = !a->repeat && p->frame + 1u == count;
    if (state->view == FRACTUS_APP_VIEW_JULIA) {
        sample(a, p->frame, count, &state->julia_params.constant_real, &state->julia_params.constant_imag);
        state->julia_needs_render = 1;
    } else {
        sample(a, p->frame, count, &state->julia_dem_params.constant_real, &state->julia_dem_params.constant_imag);
        state->julia_dem_needs_render = 1;
    }
}

void fractus_app_stop_julia_playback(fractus_app_state *state, fractus_app_view previous)
{
    if (previous == FRACTUS_APP_VIEW_JULIA) {
        state->julia_params.constant_real = state->julia_pending.constant_real;
        state->julia_params.constant_imag = state->julia_pending.constant_imag;
    } else {
        state->julia_dem_params.constant_real = state->julia_dem_pending.constant_real;
        state->julia_dem_params.constant_imag = state->julia_dem_pending.constant_imag;
    }
    state->playback = (fractus_julia_playback){0};
}
