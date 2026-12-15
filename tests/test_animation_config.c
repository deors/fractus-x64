#include "app/dispatch.h"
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
    CHECK(!state.animation_path_selected);
    click(&state, 180, 418); /* save disabled */
    CHECK(state.view == FRACTUS_APP_VIEW_FRACTALS_ANIMATION_CONFIG);
    CHECK(state.config.iterations != iterations);
    click(&state, 460, 204); /* hidden controls ignore clicks */
    CHECK(state.config_draft.julia_animation.values[FRACTUS_CIRCLE_RADIUS] == 7885);
    click(&state, 310, 98);
    CHECK(state.animation_path_selected);
    click(&state, 185, 98); /* locked while editing */
    CHECK(state.config_draft.julia_animation.path == FRACTUS_JULIA_CIRCULAR);
    click(&state, 460, 204); /* circular radius +0.01 */
    CHECK(state.config_draft.julia_animation.values[FRACTUS_CIRCLE_RADIUS] == 7985);
    escape(&state);
    CHECK(!state.animation_path_selected && state.view == FRACTUS_APP_VIEW_FRACTALS_ANIMATION_CONFIG);
    click(&state, 185, 98); /* linear */
    click(&state, 350, 152);
    CHECK(state.animation_fields[0].editing);
    strcpy(state.animation_fields[0].text, "-0.1234");
    click(&state, 430, 362); /* one way */
    CHECK(!state.config_draft.julia_animation.ping_pong);
    click(&state, 340, 362);
    CHECK(state.config_draft.julia_animation.ping_pong);
    click(&state, 430, 362);
    click(&state, 350, 152);
    CHECK(state.animation_fields[0].editing);
    escape(&state);
    CHECK(!state.animation_fields[0].editing && !state.animation_path_selected);
    click(&state, 420, 98); /* ellipse */
    click(&state, 340, 362); /* linear-only option is hidden */
    CHECK(!state.config_draft.julia_animation.ping_pong);
    click(&state, 430, 310); /* clockwise */
    CHECK(state.config_draft.julia_animation.reverse);
    click(&state, 340, 310); /* counterclockwise */
    CHECK(!state.config_draft.julia_animation.reverse);
    click(&state, 430, 310);
    click(&state, 430, 310); /* selecting again must not toggle */
    CHECK(state.config_draft.julia_animation.reverse);
    click(&state, 430, 336); /* repeat off */
    CHECK(!state.config_draft.julia_animation.repeat);
    click(&state, 340, 336);
    CHECK(state.config_draft.julia_animation.repeat);
    click(&state, 430, 336);
    click(&state, 340, 284); /* edit duration */
    CHECK(state.animation_fields[4].editing);
    strcpy(state.animation_fields[4].text, "42");
    click(&state, 265, 418); /* previous commits the active field */
    CHECK(state.view == FRACTUS_APP_VIEW_FRACTALS_PLASMA_CONFIG);
    CHECK(state.config_draft.julia_animation.seconds == 42);
    click(&state, 360, 392);
    CHECK(!state.animation_path_selected);
    click(&state, 420, 98);
    click(&state, 180, 418); /* save */
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    CHECK(fractus_config_load(state.cfg_path, &loaded) == FRACTUS_STATUS_OK);
    CHECK(loaded.iterations == iterations);
    CHECK(loaded.julia_animation.values[FRACTUS_START_REAL] == -1234);
    CHECK(loaded.julia_animation.seconds == 42);
    CHECK(loaded.julia_animation.path == FRACTUS_JULIA_ELLIPTICAL);
    CHECK(loaded.julia_animation.values[FRACTUS_CIRCLE_RADIUS] == 7985);
    CHECK(loaded.julia_animation.reverse && !loaded.julia_animation.repeat && !loaded.julia_animation.ping_pong);

    click(&state, 400, 384);
    click(&state, 360, 352);
    click(&state, 360, 392);
    click(&state, 185, 98);
    CHECK(state.config_draft.julia_animation.path == FRACTUS_JULIA_LINEAR);
    click(&state, 450, 418); /* cancel */
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    CHECK(state.config.julia_animation.path == FRACTUS_JULIA_ELLIPTICAL);
    CHECK(fractus_config_load(state.cfg_path, &loaded) == FRACTUS_STATUS_OK);
    CHECK(loaded.julia_animation.path == FRACTUS_JULIA_ELLIPTICAL);
    remove(state.cfg_path);
    fractus_font_library_shutdown(&state.fonts);
    fractus_ui_shutdown(&state.ui);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
