#include "app/julia_playback.h"

void fractus_app_start_julia_playback(fractus_app_state *state)
{
    const fractus_julia_path path = state->animation_page;
    if ((unsigned)path >= FRACTUS_JULIA_PATH_COUNT) {
        return;
    }
    state->playback = (fractus_julia_playback){
        .path = path, .settings = state->config_draft.julia_animations[path], .active = 1
    };
    if (state->animation_return_view == FRACTUS_APP_VIEW_JULIA_DEM_CONFIG) {
        state->julia_dem_params = state->julia_dem_pending;
        state->view = FRACTUS_APP_VIEW_JULIA_DEM;
    } else {
        state->julia_params = state->julia_pending;
        state->view = FRACTUS_APP_VIEW_JULIA;
    }
}

void fractus_app_update_julia_playback(fractus_app_state *state)
{
    fractus_julia_playback *p = &state->playback;
    const fractus_julia_animation *a = &p->settings;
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
    double real, imag;
    if (fractus_julia_sample_path(p->path, a, p->frame, count, &real, &imag) != FRACTUS_STATUS_OK) {
        return;
    }
    if (state->view == FRACTUS_APP_VIEW_JULIA) {
        state->julia_params.constant_real = real;
        state->julia_params.constant_imag = imag;
        state->julia_needs_render = 1;
    } else {
        state->julia_dem_params.constant_real = real;
        state->julia_dem_params.constant_imag = imag;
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
