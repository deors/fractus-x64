#include "app/dispatch.h"
#include "app/animation_config.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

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
    static fractus_app_state state;
    fractus_config loaded;
    fractus_size_u32 size = {640, 480};
    CHECK(fractus_app_buffers_init(&state.core, size) == FRACTUS_STATUS_OK);
    CHECK(fractus_ui_init(&state.ui, size) == FRACTUS_STATUS_OK);
    CHECK(fractus_font_library_load_archive(&state.fonts, FRACTUS_FONT_PATH) == FRACTUS_STATUS_OK);
    CHECK(fractus_config_init_default(&state.config) == FRACTUS_STATUS_OK);
    strcpy(state.cfg_path, "test_animation_config.cfg");
    state.view = FRACTUS_APP_VIEW_MAIN_MENU;
    state.running = 1;
    click(&state, 400, 384);
    CHECK(state.view == FRACTUS_APP_VIEW_FRACTALS_DEFAULT_CONFIG);
    click(&state, 465, 163);
    int iterations = state.config_draft.iterations;
    CHECK(iterations != state.config.iterations);
    click(&state, 360, 352);
    CHECK(state.view == FRACTUS_APP_VIEW_FRACTALS_PLASMA_CONFIG);
    click(&state, 360, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_FRACTALS_ANIMATION_CONFIG);
    fractus_julia_animation *line = &state.config_draft.julia_animations[FRACTUS_JULIA_LINEAR];
    fractus_julia_animation *circle = &state.config_draft.julia_animations[FRACTUS_JULIA_CIRCULAR];
    fractus_julia_animation *ellipse = &state.config_draft.julia_animations[FRACTUS_JULIA_ELLIPTICAL];
    CHECK(state.animation_page == FRACTUS_JULIA_LINEAR);
    click(&state, 350, 126);
    CHECK(state.animation_fields[0].editing);
    strcpy(state.animation_fields[0].text, "-0.1234");
    click(&state, 419, 336); /* last pixel of the first option */
    CHECK(line->ping_pong);
    click(&state, 420, 336); /* first pixel of the second option */
    CHECK(!line->ping_pong);
    click(&state, 346, 336); /* outside the aligned group */
    CHECK(!line->ping_pong);
    click(&state, 360, 392);
    CHECK(state.animation_page == FRACTUS_JULIA_CIRCULAR);
    /* The field ends at 419. Both five-pixel gaps must be inactive. */
    CHECK(state.animation_fields[0].bounds.x == 347);
    CHECK(state.animation_fields[0].bounds.width == 73);
    for (int x = 420; x < 425; ++x) {
        click(&state, x, 152);
        click(&state, x + 35, 152);
        CHECK(circle->values[FRACTUS_CENTER_REAL] == 0);
        CHECK(!state.animation_fields[0].editing);
    }
    click(&state, 454, 152);
    CHECK(circle->values[FRACTUS_CENTER_REAL] == -100);
    click(&state, 489, 152);
    CHECK(circle->values[FRACTUS_CENTER_REAL] == 0);
    click(&state, 460, 152); /* center real +0.01 */
    click(&state, 460, 204); /* radius +0.01 */
    CHECK(circle->values[FRACTUS_CIRCLE_RADIUS] == 7985);
    click(&state, 360, 366);
    CHECK(state.animation_page == FRACTUS_JULIA_ELLIPTICAL);
    CHECK(ellipse->values[FRACTUS_CENTER_REAL] == 0);
    click(&state, 430, 297); /* clockwise */
    click(&state, 430, 323); /* repeat off */
    click(&state, 350, 271);
    CHECK(state.animation_fields[4].editing);
    strcpy(state.animation_fields[4].text, "42");
    click(&state, 265, 379);
    CHECK(state.animation_page == FRACTUS_JULIA_CIRCULAR);
    CHECK(ellipse->reverse && !ellipse->repeat && ellipse->seconds == 42);
    CHECK(!circle->reverse && circle->repeat && circle->seconds == 15);
    click(&state, 265, 366);
    CHECK(state.animation_page == FRACTUS_JULIA_LINEAR);
    CHECK(!line->reverse && line->repeat && line->seconds == 15);
    click(&state, 265, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_FRACTALS_PLASMA_CONFIG);
    click(&state, 360, 392);
    click(&state, 360, 392);
    click(&state, 360, 366);
    click(&state, 360, 379); /* disabled next */
    CHECK(state.animation_page == FRACTUS_JULIA_ELLIPTICAL);
    click(&state, 180, 379);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    CHECK(fractus_config_load(state.cfg_path, &loaded) == FRACTUS_STATUS_OK);
    CHECK(loaded.iterations == iterations);
    line = &loaded.julia_animations[FRACTUS_JULIA_LINEAR];
    circle = &loaded.julia_animations[FRACTUS_JULIA_CIRCULAR];
    ellipse = &loaded.julia_animations[FRACTUS_JULIA_ELLIPTICAL];
    CHECK(line->values[FRACTUS_START_REAL] == -1234 && !line->ping_pong);
    CHECK(!line->reverse && !circle->reverse && ellipse->reverse);
    CHECK(line->repeat && circle->repeat && !ellipse->repeat);
    CHECK(line->seconds == 15 && circle->seconds == 15 && ellipse->seconds == 42);
    CHECK(circle->values[FRACTUS_CENTER_REAL] == 100 && ellipse->values[FRACTUS_CENTER_REAL] == 0);
    CHECK(circle->values[FRACTUS_CIRCLE_RADIUS] == 7985);
    click(&state, 400, 384);
    click(&state, 360, 352);
    click(&state, 360, 392);
    click(&state, 430, 284);
    CHECK(state.config_draft.julia_animations[FRACTUS_JULIA_LINEAR].reverse);
    escape(&state);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    CHECK(!state.config.julia_animations[FRACTUS_JULIA_LINEAR].reverse);

    /* Restore all five pages without changing the display preferences. */
    state.config.plasma_circular_count = 64;
    state.config.drawing_video_mode = 2;
    state.config.graphic_output_format = FRACTUS_GRAPHIC_OUTPUT_PNG;
    state.config.palette[42].r = 17;
    state.config.default_palette[42].b = 23;
    CHECK(fractus_config_save(state.cfg_path, &state.config) == FRACTUS_STATUS_OK);
    click(&state, 400, 404);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    CHECK(state.config.julia_animations[FRACTUS_JULIA_LINEAR].values[FRACTUS_START_REAL] == -8350);
    CHECK(state.julia_params.max_iterations == 250);
    CHECK(fractus_config_load(state.cfg_path, &loaded) == FRACTUS_STATUS_OK);
    CHECK(loaded.julia_animations[FRACTUS_JULIA_LINEAR].values[FRACTUS_START_REAL] == -8350);
    CHECK(loaded.julia_animations[FRACTUS_JULIA_LINEAR].values[FRACTUS_START_IMAG] == 2321);
    CHECK(loaded.julia_animations[FRACTUS_JULIA_LINEAR].values[FRACTUS_END_REAL] == -7450);
    CHECK(loaded.julia_animations[FRACTUS_JULIA_LINEAR].values[FRACTUS_END_IMAG] == 1130);
    CHECK(ellipse->seconds == 15 && !ellipse->reverse && circle->values[FRACTUS_CIRCLE_RADIUS] == 7885);
    CHECK(loaded.iterations == 250 && loaded.plasma_circular_count == 320);
    CHECK(loaded.drawing_video_mode == 2 && loaded.graphic_output_format == FRACTUS_GRAPHIC_OUTPUT_PNG);
    CHECK(loaded.palette[42].r == 17 && loaded.default_palette[42].b == 23);
    remove(state.cfg_path);
    fractus_font_library_shutdown(&state.fonts);
    fractus_ui_shutdown(&state.ui);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
