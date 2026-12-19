#include "app/dispatch.h"
#include "app/julia_playback.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

static int check_video_json(const char *mp4, unsigned frames)
{
    char path[520], data[4096] = {0}, expected[64];
    snprintf(path, sizeof(path), "%.*s.json", (int)strlen(mp4) - 4, mp4);
    if (!frames) return !fractus_formats_file_exists(path);
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    size_t bytes = fread(data, 1, sizeof(data) - 1, file);
    fclose(file);
    snprintf(expected, sizeof(expected), "\"frame_count\": %u,", frames);
    return bytes && strstr(data, expected) && strstr(data, "\"path\": \"circular\"")
        && strstr(data, "\"constant_real\": 0.7985") && strstr(data, "\"coordinates\"");
}

static void click(fractus_app_state *state, int x, int y)
{
    fractus_ui_context *ui = &state->ui;
    fractus_ui_begin_frame(ui);
    ui->press_pending = 1;
    ui->press_event.buttons.left = 1;
    ui->press_event.position = (fractus_point_i32){x, y};
    fractus_app_dispatch(state);
    fractus_ui_begin_frame(ui);
    ui->release_pending = 1;
    ui->release_event.buttons.left = 1;
    ui->release_event.position = ui->press_event.position;
    fractus_app_dispatch(state);
}

static void escape(fractus_app_state *state)
{
    fractus_ui_begin_frame(&state->ui);
    state->ui.key_press_pending = 1;
    state->ui.key_pressed = FRACTUS_PLATFORM_KEY_ESCAPE;
    fractus_app_dispatch(state);
}

int main(void)
{
    const uint64_t gib = UINT64_C(1) << 30;
    CHECK(fractus_julia_cache_limit(32 * gib, 16 * gib) == 4 * gib);
    CHECK(fractus_julia_cache_limit(16 * gib, 8 * gib) == 2 * gib);
    CHECK(fractus_julia_cache_limit(8 * gib, 4 * gib) == gib);
    CHECK(fractus_julia_cache_limit(4 * gib, 2 * gib) == gib / 2);
    CHECK(fractus_julia_cache_limit(32 * gib, 3 * gib) == 3 * gib / 2);
    CHECK(fractus_julia_cache_limit(8 * gib, 3 * gib / 4) == gib / 4);
    CHECK(fractus_julia_cache_limit(8 * gib, gib / 2) == 0);
    uint64_t cycle = fractus_julia_frame_bytes((fractus_size_u32){2880, 1800}) * 15 * FRACTUS_JULIA_FPS;
    CHECK(cycle > 2 * gib && cycle < 4 * gib);
    static fractus_app_state state;

    fractus_size_u32 size = {640, 480};
    CHECK(fractus_app_buffers_init(&state.core, size) == FRACTUS_STATUS_OK);
    CHECK(fractus_ui_init(&state.ui, size) == FRACTUS_STATUS_OK);
    CHECK(fractus_font_library_load_archive(&state.fonts, FRACTUS_FONT_PATH) == FRACTUS_STATUS_OK);
    CHECK(fractus_config_init_default(&state.config) == FRACTUS_STATUS_OK);
    state.running = 1;
    state.config.iterations = 20;
    fractus_app_reset_fractal_parameters(&state.mandelbrot_params, &state.mandelbrot_dem_params,
        &state.julia_params, &state.julia_dem_params, &state.biomorph_params, &state.plasma_rectangular_params,
        &state.plasma_circular_params, &state.plasma_fractint_params, &state.lorenz_params, &state.config);
    fractus_julia_animation *a = &state.config.julia_animations[FRACTUS_JULIA_CIRCULAR];
    a->seconds = 1;
    static uint8_t first[640 * 480];
    for (int dem = 0; dem <= 1; ++dem) {
        double *real = dem ? &state.julia_dem_params.constant_real : &state.julia_params.constant_real;
        double original = *real;
        state.view = FRACTUS_APP_VIEW_JULIA_MENU;
        click(&state, dem ? 405 : 205, 97);
        CHECK(state.view == (dem ? FRACTUS_APP_VIEW_JULIA_DEM_CONFIG : FRACTUS_APP_VIEW_JULIA_CONFIG));
        click(&state, 320, 414);
        CHECK(!state.playback.active && state.view == FRACTUS_APP_VIEW_JULIA_ANIMATION);
        click(&state, 320, 98);
        CHECK(state.animation_page == FRACTUS_JULIA_CIRCULAR);
        click(&state, 460, 202);
        CHECK(state.config_draft.julia_animations[FRACTUS_JULIA_CIRCULAR].values[FRACTUS_CIRCLE_RADIUS] == 7985);
        CHECK(a->values[FRACTUS_CIRCLE_RADIUS] == 7885);
        escape(&state);
        CHECK(state.animation_page == FRACTUS_JULIA_PATH_COUNT);
        click(&state, 420, 418);
        CHECK(state.view == (dem ? FRACTUS_APP_VIEW_JULIA_DEM_CONFIG : FRACTUS_APP_VIEW_JULIA_CONFIG));
        click(&state, 320, 414);
        click(&state, 320, 98);
        click(&state, 460, 202);
        click(&state, 195, 418);
        CHECK(state.playback.active);
        /* Playback must be independent of subsequent draft changes. */
        state.config_draft.julia_animations[FRACTUS_JULIA_CIRCULAR] = *a;
        fractus_ui_begin_frame(&state.ui);
        fractus_app_dispatch(&state);
        CHECK(state.running && state.present_is_drawing && fabs(*real - 0.7985) < 1e-10);
        memcpy(first, state.core.drawing_framebuffer.index_pixels, sizeof(first));
        state.drawing_presented_once = 1;
        fractus_app_dispatch(&state);
        CHECK(state.running && state.playback.frame == 1);
        CHECK(memcmp(first, state.core.drawing_framebuffer.index_pixels, sizeof(first)) != 0);
        state.ui.key_press_pending = 1;
        state.ui.key_pressed = ' ';
        fractus_app_dispatch(&state);
        CHECK(state.playback.paused && state.playback.frame == 1);
        fractus_app_dispatch(&state);
        CHECK(!state.playback.paused && state.playback.frame == 2);
        fractus_ui_begin_frame(&state.ui);
        for (unsigned i = 3; i <= FRACTUS_JULIA_FPS; ++i) {
            fractus_app_dispatch(&state);
            CHECK(state.running && state.present_is_drawing);
            CHECK(state.playback.frame == i % FRACTUS_JULIA_FPS);
        }
        CHECK(memcmp(first, state.core.drawing_framebuffer.index_pixels, sizeof(first)) == 0);
        CHECK(state.playback.cache_capacity == FRACTUS_JULIA_FPS);
        CHECK(!state.has_render_time);
        for (unsigned i = 1; i <= FRACTUS_JULIA_FPS; ++i) {
            state.has_render_time = 1;
            fractus_app_dispatch(&state);
            CHECK(state.playback.frame == i % FRACTUS_JULIA_FPS);
            CHECK(!state.has_render_time && state.running);
        }
        CHECK(memcmp(first, state.core.drawing_framebuffer.index_pixels, sizeof(first)) == 0);
        double *xmin = dem ? &state.julia_dem_params.xmin : &state.julia_params.xmin;
        double before_zoom = *xmin;
        *xmin += 0.1;
        CHECK(!fractus_app_restore_julia_frame(&state));
        *xmin = before_zoom;
        CHECK(fractus_app_restore_julia_frame(&state));
        if (getenv("FRACTUS_TEST_MP4")) {
            state.platform.initialized = 1;
            /* Start mid-cycle, with valid frames on both sides of each gap. */
            state.playback.frame = 12;
            for (unsigned i = 0; i < FRACTUS_JULIA_FPS; i += 3) {
                free(state.playback.cache[i]);
                state.playback.cache[i] = NULL;
            }
            state.ui.key_press_pending = 1;
            state.ui.key_pressed = 'V';
            fractus_app_dispatch(&state);
            printf("MP4: %s %s\n", state.playback.video_path, state.playback.video_message);
            CHECK(state.playback.video && state.playback.frame == 0 && state.playback.recorded == 1);
            state.drawing_presented_once = 1;
            fractus_ui_begin_frame(&state.ui);
            state.playback.paused = 1;
            state.drawing_footer_visible = 1;
            state.ui.key_press_pending = 1;
            state.ui.key_pressed = 'G';
            fractus_app_dispatch(&state);
            CHECK(state.playback.recorded == 1 && state.drawing_footer_visible);
            const char *video_name = strrchr(state.playback.video_path, '/');
            CHECK(video_name && state.last_saved_filename[0]);
            CHECK(strncmp(video_name + 1, state.last_saved_filename, 11) != 0);
            printf("MP4: frame %s\n", state.last_saved_filename);
            fractus_ui_begin_frame(&state.ui);
            state.playback.paused = 0;
            for (unsigned i = 1; i < FRACTUS_JULIA_FPS; ++i) {
                fractus_app_dispatch(&state);
                CHECK(state.playback.recorded == i + 1);
                CHECK(state.has_render_time == (i % 3 == 0));
            }
            CHECK(!state.playback.video && fractus_formats_file_exists(state.playback.video_path));
            CHECK(check_video_json(state.playback.video_path, FRACTUS_JULIA_FPS));
            CHECK(state.playback.recorded_from_cache == 20);
            state.ui.key_press_pending = 1;
            state.ui.key_pressed = 'V';
            fractus_app_dispatch(&state);
            CHECK(state.playback.recorded_from_cache == 1 && !state.has_render_time);
            state.drawing_presented_once = 1;
            fractus_ui_begin_frame(&state.ui);
            for (unsigned i = 1; i < FRACTUS_JULIA_FPS; ++i) {
                fractus_app_dispatch(&state);
                CHECK(!state.has_render_time);
            }
            CHECK(!state.playback.video && state.playback.recorded_from_cache == FRACTUS_JULIA_FPS);
            CHECK(fractus_formats_file_exists(state.playback.video_path));
            state.ui.key_press_pending = 1;
            state.ui.key_pressed = 'v';
            fractus_app_dispatch(&state);
            CHECK(state.playback.video);
            state.drawing_presented_once = 1;
            fractus_ui_begin_frame(&state.ui);
            fractus_app_dispatch(&state);
            state.ui.key_press_pending = 1;
            state.ui.key_pressed = 'V';
            fractus_app_dispatch(&state);
            CHECK(!state.playback.video && state.playback.recorded == 2);
            CHECK(check_video_json(state.playback.video_path, 2));
            CHECK(fractus_formats_file_exists(state.playback.video_path));
            fractus_ui_begin_frame(&state.ui);
            state.ui.key_press_pending = 1;
            state.ui.key_pressed = 'v';
            fractus_app_dispatch(&state);
            CHECK(state.playback.video);
            char cancelled[528];
            snprintf(cancelled, sizeof(cancelled), "%s.part", state.playback.video_path);
            char mp4[512];
            snprintf(mp4, sizeof(mp4), "%s", state.playback.video_path);
            escape(&state);
            CHECK(check_video_json(mp4, 0));
            CHECK(!state.playback.active && !fractus_formats_file_exists(cancelled));
            state.platform.initialized = 0;
        }
        state.playback.settings.repeat = 0;
        CHECK(!fractus_app_restore_julia_frame(&state));
        if (state.playback.active) escape(&state);
        CHECK(!state.playback.active && *real == original);
        CHECK(!state.playback.cache && !state.playback.cache_capacity);
        state.view = FRACTUS_APP_VIEW_JULIA_MENU;
        click(&state, dem ? 405 : 205, 97);
        click(&state, 320, 414);
        click(&state, 195, 418);
        CHECK(!state.playback.active && state.view == FRACTUS_APP_VIEW_JULIA_ANIMATION);
        click(&state, dem ? 420 : 195, 98);
        click(&state, 195, 418);
        CHECK(state.playback.active);
        CHECK(state.playback.path == (dem ? FRACTUS_JULIA_ELLIPTICAL : FRACTUS_JULIA_LINEAR));
        fractus_ui_begin_frame(&state.ui);
        fractus_app_dispatch(&state);
        CHECK(state.running && state.present_is_drawing);
        escape(&state);
        state.view = FRACTUS_APP_VIEW_JULIA_MENU;
        click(&state, dem ? 405 : 205, 97);
        click(&state, 195, 414);
        CHECK(!state.playback.active && state.view == (dem ? FRACTUS_APP_VIEW_JULIA_DEM : FRACTUS_APP_VIEW_JULIA));
        escape(&state);
    }

    state.view = FRACTUS_APP_VIEW_JULIA;
    state.playback.active = 1;
    state.drawing_presented_once = 1;
    fractus_ui_begin_frame(&state.ui);
    state.playback.path = FRACTUS_JULIA_ELLIPTICAL;
    state.playback.settings = state.config.julia_animations[state.playback.path];
    a = &state.playback.settings;
    a->seconds = 1;
    a->reverse = 1;
    state.playback.frame = FRACTUS_JULIA_FPS - 1;
    fractus_app_update_julia_playback(&state);
    CHECK(state.playback.frame == 0);
    fractus_app_update_julia_playback(&state);
    CHECK(state.julia_params.constant_imag < 0);
    state.playback.path = FRACTUS_JULIA_LINEAR;
    state.playback.settings = state.config.julia_animations[state.playback.path];
    a = &state.playback.settings;
    a->seconds = 1;
    a->reverse = 0;
    state.playback.frame = FRACTUS_JULIA_FPS - 1;
    fractus_app_update_julia_playback(&state);
    CHECK(fabs(state.julia_params.constant_real + 0.8350) < 1e-10);
    CHECK(fabs(state.julia_params.constant_imag - 0.2321) < 1e-10);
    state.playback.frame = FRACTUS_JULIA_FPS / 2 - 1;
    fractus_app_update_julia_playback(&state);
    CHECK(fabs(state.julia_params.constant_imag - 0.1130) < 1e-10);
    CHECK(fabs(state.julia_params.constant_real + 0.7450) < 1e-10);
    a->ping_pong = 0;
    a->repeat = 0;
    state.playback.frame = 0;
    for (unsigned i = 1; i < FRACTUS_JULIA_FPS; ++i) {
        fractus_app_update_julia_playback(&state);
        CHECK(state.playback.frame == i);
    }
    fractus_app_update_julia_playback(&state);
    CHECK(state.playback.finished && fabs(state.julia_params.constant_imag - 0.1130) < 1e-10);
    fractus_framebuffer_shutdown(&state.zone_overlay_framebuffer);
    fractus_font_library_shutdown(&state.fonts);
    fractus_ui_shutdown(&state.ui);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
