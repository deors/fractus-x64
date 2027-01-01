#include "app/dispatch.h"
#include "app/hud.h"
#include "app/zoom.h"
#include "app/attractor_view.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

static void click(fractus_app_state *state, int x, int y)
{
    fractus_ui_context *ui = &state->ui;
    fractus_ui_begin_frame(ui);
    ui->press_pending = 1;
    ui->press_event.buttons.right = 0;
    ui->press_event.buttons.left = 1;
    ui->press_event.position = (fractus_point_i32){x, y};
    fractus_app_dispatch(state);
    fractus_ui_begin_frame(ui);
    ui->release_pending = 1;
    ui->release_event.buttons.right = 0;
    ui->release_event.buttons.left = 1;
    ui->release_event.position = ui->press_event.position;
    fractus_app_dispatch(state);
}

static void press_key(fractus_app_state *state, uint32_t key)
{
    fractus_ui_begin_frame(&state->ui);
    state->ui.key_press_pending = 1;
    state->ui.key_pressed = key;
    fractus_app_dispatch(state);
}

static void right_button(fractus_app_state *state, int x, int y, int down)
{
    fractus_ui_context *ui = &state->ui;
    fractus_ui_begin_frame(ui);
    ui->pointer_position = (fractus_point_i32){x, y};
    if (down && !ui->buttons_down.right) {
        ui->press_event.buttons.left = 0;
        ui->press_pending = ui->press_event.buttons.right = 1;
        ui->press_event.position = ui->pointer_position;
    } else if (!down) {
        ui->release_event.buttons.left = 0;
        ui->release_pending = ui->release_event.buttons.right = 1;
        ui->release_event.position = ui->pointer_position;
    }
    ui->buttons_down.right = down;
    fractus_app_dispatch(state);
}

static int check_pan(fractus_app_state *state)
{
    fractus_attractor_window initial = state->attractor_visible;
    fractus_app_view view = state->view;
    double angle = state->flow_camera.rot_y;
    int count = state->zoom_history.count;
    right_button(state, 100, 100, 1);
    right_button(state, 120, 110, 1);
    CHECK(state->attractor_panning && state->present_framebuffer == &state->zone_overlay_framebuffer);
    CHECK(state->zoom_history.count == count && state->attractor_visible.xmin == initial.xmin);
    right_button(state, 145, 130, 0);
    fractus_attractor_window moved = state->attractor_visible;
    CHECK(!state->attractor_panning && state->view == view && state->zoom_history.count == count + 1);
    CHECK(moved.xmin < initial.xmin && moved.ymin > initial.ymin && state->flow_camera.rot_y == angle);
    CHECK(fabs((moved.xmax - moved.xmin) - (initial.xmax - initial.xmin)) < 1e-10);
    CHECK(fabs((moved.ymax - moved.ymin) - (initial.ymax - initial.ymin)) < 1e-10);
    press_key(state, 'x');
    CHECK(state->attractor_visible.xmin == initial.xmin && state->attractor_visible.ymin == initial.ymin);
    press_key(state, 'z');
    CHECK(state->attractor_visible.xmin == moved.xmin && state->attractor_visible.ymin == moved.ymin);
    press_key(state, 's');
    right_button(state, 100, 100, 1);
    right_button(state, 100, 100, 0);
    CHECK(state->view == view && !state->zone_selection.active && !state->attractor_panning);
    return 0;
}

static int check_map_trail(fractus_app_state *state)
{
    fractus_framebuffer *fb = &state->core.drawing_framebuffer;
    size_t bytes = (size_t)fb->pitch_pixels * fb->size.height;
    uint8_t *saved = malloc(bytes);
    CHECK(saved);
    memcpy(saved, fb->index_pixels, bytes);
    fractus_palette palette = fb->palette;
    press_key(state, 'a');
    CHECK(state->map_animating && state->map_trail && state->trail_palette_saved);
    size_t lit = 0;
    for (size_t i = 0; i < bytes; ++i) lit += fb->index_pixels[i] >= 64;
    CHECK(lit == 13);
    fractus_attractor_2d_params map = *fractus_active_map(state);
    map.window = state->attractor_visible;
    for (unsigned i = 0; i < 45; ++i) {
        fb->palette = palette;
        CHECK(fractus_map_draw_trail(fb, &map, &state->map_trail, 1000 + 100*i, 0));
    }
    size_t older = 0;
    for (size_t i = 0; i < bytes; ++i) older += fb->index_pixels[i] >= 64 && fb->index_pixels[i] < 200;
    CHECK(older > 100);
    press_key(state, 'A');
    CHECK(!state->map_animating && !state->map_trail && !state->trail_palette_saved);
    CHECK(!memcmp(saved, fb->index_pixels, bytes) && !memcmp(&palette, &fb->palette, sizeof(palette)));
    free(saved);
    return 0;
}

static int check_rotation_panel(fractus_app_state *state)
{
    fractus_framebuffer *fb = &state->core.ui_framebuffer;
    fractus_attractor_3d_params flow = {.kind = FRACTUS_FLOW_LORENZ,
        .projection = FRACTUS_FLOW_PROJECTION_CUSTOM, .rot_x = 35, .rot_y = -45, .rot_z = 12};
    fractus_graphic_metadata meta = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    size_t bytes = (size_t)fb->rgba_pitch_bytes * fb->size.height;
    uint8_t *original = malloc(bytes);
    CHECK(original);
    CHECK(fractus_app_draw_graphic_metadata_panel(fb, &state->fonts, &meta, 0) == FRACTUS_STATUS_OK);
    memcpy(original, fb->rgba_pixels, bytes);
    double *axes[] = {&meta.params.flow.rot_x, &meta.params.flow.rot_y, &meta.params.flow.rot_z};
    for (int i = 0; i < 3; ++i) {
        *axes[i] += 1;
        memcpy(fb->rgba_pixels, original, bytes);
        CHECK(fractus_app_draw_graphic_metadata_panel(fb, &state->fonts, &meta, 0) == FRACTUS_STATUS_OK);
        CHECK(memcmp(original, fb->rgba_pixels, bytes) != 0);
        *axes[i] -= 1;
    }
    fractus_framebuffer_end_chrome(fb);
    free(original);
    return 0;
}

int main(void)
{
    static fractus_app_state state;
    fractus_size_u32 size = {640, 480};
    CHECK(fractus_app_buffers_init(&state.core, size) == FRACTUS_STATUS_OK);
    CHECK(fractus_ui_init(&state.ui, size) == FRACTUS_STATUS_OK);
    CHECK(fractus_font_library_load_archive(&state.fonts, FRACTUS_FONT_PATH) == FRACTUS_STATUS_OK);
    CHECK(fractus_config_init_default(&state.config) == FRACTUS_STATUS_OK);
    CHECK(check_rotation_panel(&state) == 0);
    state.view = FRACTUS_APP_VIEW_MAIN_MENU;
    state.running = 1;
    click(&state, 100, 220);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU);
    /* Start Sprott directly, without touching any field or priming another orbit. */
    uint8_t previous_mode = state.config.drawing_video_mode;
    state.config.drawing_video_mode = FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2880X1800;
    click(&state, 55, 285);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTOR_3D && state.flow_camera.kind == FRACTUS_FLOW_SPROTT_F);
    CHECK(state.flow_camera.projection == FRACTUS_FLOW_PROJECTION_XZ);
    CHECK(state.flow_camera.rot_x == 0 && state.flow_camera.rot_y == 0 && state.flow_camera.rot_z == 0);
    fractus_framebuffer *sprott = &state.core.drawing_framebuffer;
    CHECK(sprott->size.width == 2880 && sprott->size.height == 1800);
    unsigned drawn = 0;
    for (unsigned y = 0; y < sprott->size.height; ++y)
        for (unsigned x = 0; x < sprott->size.width; ++x)
            drawn += sprott->index_pixels[y*sprott->pitch_pixels+x] != 0;
    CHECK(drawn > 10000);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    state.config.drawing_video_mode = previous_mode;
    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 309);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU);
    click(&state, 55, 93);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU);
    click(&state, 380, 443);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    click(&state, 100, 240);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU);
    click(&state, 55, 356);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU);
    state.henon_params = (fractus_attractor_2d_params){1.4, 0.3, 0, 0, 1000, 100000, 1, 255, {0}, FRACTUS_MAP_HENON, 0, 0, 0, 0, 0, 0, 0};
    state.lorenz_params.sigma = 10.0;

    click(&state, 55, 116);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_HENON);
    char *exponent = state.attractor_fields.map[2].text;
    CHECK(strcmp(exponent, "5") == 0);
    for (int i = 0; i < 9; ++i) click(&state, 393, 176);
    CHECK(strcmp(exponent, "12") == 0);
    for (int i = 0; i < 12; ++i) click(&state, 358, 176);
    CHECK(strcmp(exponent, "2") == 0);
    strcpy(exponent, "13");
    click(&state, 260, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG);
    strcpy(exponent, "1");
    click(&state, 260, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG);
    strcpy(exponent, "12");
    click(&state, 260, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D);
    CHECK(state.henon_params.iterations == UINT64_C(1000000000000));
    /* Return to the form without starting the trillion-point render. */
    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 116);
    CHECK(strcmp(exponent, "12") == 0);
    strcpy(exponent, "5");
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU);
    CHECK(state.henon_params.iterations == FRACTUS_MAP_MAX_STEPS);
    state.henon_params.iterations = 100000;

    click(&state, 55, 116);
    click(&state, 393, 176);
    strcpy(state.attractor_fields.map[0].text, "-2");
    click(&state, 260, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG);
    CHECK(state.attractor_fields.map_error && state.henon_params.a == 1.4);
    strcpy(state.attractor_fields.map[0].text, "1.4");
    click(&state, 260, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D && state.running);
    CHECK(state.henon_params.iterations == 1000000);
    CHECK(state.lorenz_params.sigma == 10.0);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && !state.attractor_needs_render);
    CHECK(state.attractor_visible.enabled && state.zoom_history.count == 1);
    CHECK(state.attractor_visible.xmin < -1.28 && state.attractor_visible.xmax > 1.27);
    CHECK(check_map_trail(&state) == 0);
    press_key(&state, 's');
    CHECK(state.zone_selection.active);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(!state.zone_selection.active && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D);

    /* Exercise the selection transform without requiring an SDL window. */
    fractus_attractor_window initial = state.attractor_visible;
    fractus_attractor_window zoom = initial;
    CHECK(fractus_app_apply_complex_selection(&state.core.drawing_framebuffer,
        &zoom.xmin, &zoom.xmax, &zoom.ymin, &zoom.ymax, NULL,
        (fractus_point_i32){20, 20}, (fractus_point_i32){140, 110}));
    CHECK(zoom.xmin > initial.xmin && zoom.xmax < initial.xmax && zoom.ymax < initial.ymax);
    CHECK(fractus_app_zoom_history_push(&state.zoom_history, zoom.xmin, zoom.xmax, zoom.ymin, zoom.ymax, NULL));
    press_key(&state, 'a');
    CHECK(state.map_animating && state.map_trail);
    state.attractor_visible = zoom;
    press_key(&state, 'x');
    CHECK(state.attractor_visible.xmin == initial.xmin && state.attractor_visible.ymax == initial.ymax);
    press_key(&state, 'z');
    CHECK(state.attractor_visible.xmin == zoom.xmin && state.attractor_visible.ymax == zoom.ymax);
    CHECK(state.map_animating && state.map_trail);
    press_key(&state, 'a');
    CHECK(!state.map_trail && state.attractor_visible.xmin == zoom.xmin);
    CHECK(!state.henon_params.window.enabled);
    CHECK(check_pan(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view != FRACTUS_APP_VIEW_ATTRACTOR_2D);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 116);
    CHECK(!state.attractor_fields.panel.manual);
    CHECK(state.attractor_fields.panel.top == 98 && state.attractor_fields.panel.bottom == 356);
    click(&state, 460, 148);
    CHECK(state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.panel.limits[0].text, "-1.500") == 0);
    for (int i = 0; i < 4; ++i) {
        int y = 183 + 26 * i;
        char original[32];
        strcpy(original, state.attractor_fields.panel.limits[i].text);
        CHECK(state.attractor_fields.panel.limits[i].bounds.x == 479);
        click(&state, 543, y);
        click(&state, 574, y);
        click(&state, 578, y);
        click(&state, 609, y);
        CHECK(strcmp(original, state.attractor_fields.panel.limits[i].text) == 0);
        click(&state, 579, y);
        CHECK(strcmp(original, state.attractor_fields.panel.limits[i].text) != 0);
        click(&state, 544, y);
        CHECK(strcmp(original, state.attractor_fields.panel.limits[i].text) == 0);
    }
    click(&state, 570, 183);
    click(&state, 460, 124);
    CHECK(!state.attractor_fields.panel.manual);
    click(&state, 596, 183);
    click(&state, 460, 148);
    CHECK(strcmp(state.attractor_fields.panel.limits[0].text, "-1.600") == 0);
    click(&state, 520, 183);
    strcpy(state.attractor_fields.panel.limits[0].text, "-1.2");
    press_key(&state, FRACTUS_PLATFORM_KEY_RETURN);
    CHECK(strcmp(state.attractor_fields.panel.limits[0].text, "-1.200") == 0);
    strcpy(state.attractor_fields.panel.limits[0].text, "2");
    click(&state, 260, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && state.attractor_fields.panel.error);
    strcpy(state.attractor_fields.panel.limits[0].text, "-0.7");
    strcpy(state.attractor_fields.panel.limits[3].text, "0.1");
    click(&state, 260, 392);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D && state.henon_params.window.enabled);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.zoom_history.count == 1 && state.attractor_visible.xmin == -0.7 && state.attractor_visible.ymax == 0.1);

    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    state.lorenz_params = (fractus_attractor_3d_params){
        10, 28, 8.0 / 3.0, 0.01, 10000, FRACTUS_FLOW_PROJECTION_XZ,
        0, 0, 0, 0, 256, {0}, FRACTUS_FLOW_LORENZ, 0, 0, 0};
    click(&state, 55, 69);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_LORENZ);
    CHECK(strcmp(fractus_projection_axes(state.flow_pending.projection), "XZ") == 0);
    click(&state, 498, 287);
    CHECK(strcmp(fractus_projection_axes(state.flow_pending.projection), "XY") == 0);
    click(&state, 538, 287);
    CHECK(strcmp(fractus_projection_axes(state.flow_pending.projection), "YZ") == 0);
    double u, v;
    fractus_flow_project_point_3d(1, 2, 3, state.flow_pending.rot_x, state.flow_pending.rot_y,
        state.flow_pending.rot_z, &u, &v);
    CHECK(fabs(u - 2) < 1e-10 && fabs(v - 3) < 1e-10);
    click(&state, 588, 287);
    CHECK(strcmp(fractus_projection_axes(state.flow_pending.projection), "UV") == 0);
    CHECK(state.flow_pending.rot_x == 35 && state.flow_pending.rot_y == 45);
    state.flow_pending.rot_x = state.flow_pending.rot_y = state.flow_pending.rot_z = 0;
    click(&state, 498, 287);
    click(&state, 588, 287);
    CHECK(state.flow_pending.rot_x == 0 && state.flow_pending.rot_y == 0 && state.flow_pending.rot_z == 0);
    click(&state, 448, 287);
    CHECK(!state.attractor_fields.panel.manual);
    click(&state, 460, 97);
    CHECK(state.attractor_fields.panel.manual);
    click(&state, 596, 133);
    CHECK(strcmp(state.attractor_fields.panel.limits[0].text, "-34.000") == 0);
    click(&state, 260, 443);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTOR_3D && state.lorenz_params.window.enabled);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.zoom_history.count == 1 && state.attractor_visible.xmin == -34);
    CHECK(state.henon_params.window.xmin == -0.7);
    press_key(&state, 's');
    CHECK(state.zone_selection.active);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(!state.zone_selection.active && state.view == FRACTUS_APP_VIEW_ATTRACTOR_3D);
    CHECK(fractus_app_zoom_history_push(&state.zoom_history, -8, 8, 16, 32, NULL));
    press_key(&state, 'x');
    CHECK(state.attractor_visible.xmin == -34);
    press_key(&state, 'z');
    CHECK(state.attractor_visible.xmin == -8 && state.attractor_visible.ymax == 32);
    CHECK(state.lorenz_params.window.xmin == -34);

    fractus_framebuffer *fb = &state.core.drawing_framebuffer;
    size_t bytes = (size_t)fb->pitch_pixels * fb->size.height;
    uint8_t *before = malloc(bytes);
    CHECK(before && state.flow_cache.samples);
    memcpy(before, fb->index_pixels, bytes);
    double center = state.flow_cache.z_center;
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = state.ui.press_pending = state.ui.press_event.buttons.left = 1;
    state.ui.press_event.position = (fractus_point_i32){200, 200};
    state.ui.pointer_position = (fractus_point_i32){250, 220};
    fractus_app_dispatch(&state);
    CHECK(state.flow_dragging && state.flow_camera.projection == FRACTUS_FLOW_PROJECTION_CUSTOM);
    CHECK(state.flow_camera.rot_x < 0 && state.flow_camera.rot_y > 0);
    CHECK(state.lorenz_params.projection == FRACTUS_FLOW_PROJECTION_XZ);
    CHECK(state.attractor_visible.ymax == 32 - center && state.attractor_visible.xmin == -8);
    CHECK(memcmp(before, fb->index_pixels, bytes) != 0);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = 0;
    state.ui.release_pending = state.ui.release_event.buttons.left = 1;
    state.ui.release_event.position = state.ui.pointer_position;
    fractus_app_dispatch(&state);
    CHECK(!state.flow_dragging);
    memcpy(before, fb->index_pixels, bytes);
    fractus_attractor_3d_params saved = state.flow_camera;
    saved.window = state.attractor_visible;
    CHECK(fractus_fractal_render_flow(fb, &saved) == FRACTUS_STATUS_OK);
    CHECK(memcmp(before, fb->index_pixels, bytes) == 0);
    fractus_palette original = fb->palette;
    fractus_attractor_3d_params full = saved;
    full.window = (fractus_attractor_window){1, -40, 40, -30, 30};
    CHECK(fractus_flow_draw_trail(fb, &full, &state.flow_cache, 0));
    size_t initial_pixels = 0;
    for (size_t i = 0; i < bytes; ++i) initial_pixels += fb->index_pixels[i] != 0;
    CHECK(initial_pixels == 13);
    fractus_flow_reset_trail(&state.flow_cache);
    fb->palette = original;
    memcpy(fb->index_pixels, before, bytes);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail && state.trail_palette_saved);
    CHECK(memcmp(before, fb->index_pixels, bytes) != 0);
    CHECK(memcmp(&original, &fb->palette, sizeof(original)) != 0);
    fractus_ui_begin_frame(&state.ui);
    state.ui.key_pressed = 'a';
    state.ui.key_press_pending = state.ui.key_press_repeat = 1;
    fractus_app_dispatch(&state);
    CHECK(state.flow_animating);
    press_key(&state, 'A');
    CHECK(!state.flow_animating && !state.trail_palette_saved && !state.flow_cache.trail);
    CHECK(memcmp(before, fb->index_pixels, bytes) == 0);
    CHECK(memcmp(&original, &fb->palette, sizeof(original)) == 0);
    press_key(&state, 'a');
    press_key(&state, 'x');
    CHECK(state.flow_animating);
    saved.window = state.attractor_visible;
    memcpy(before, fb->index_pixels, bytes);
    fb->palette = original;
    CHECK(fractus_flow_draw_trail(fb, &saved, &state.flow_cache, UINT64_MAX));
    CHECK(memcmp(before, fb->index_pixels, bytes) != 0);
    free(before);
    fractus_ui_begin_frame(&state.ui);
    state.ui.press_pending = state.ui.release_pending = 1;
    state.ui.press_event.buttons.left = state.ui.release_event.buttons.left = 1;
    state.ui.press_event.position = (fractus_point_i32){210, 220};
    state.ui.release_event.position = (fractus_point_i32){260, 220};
    fractus_app_dispatch(&state);
    CHECK(state.flow_animating && state.flow_camera.rot_y != saved.rot_y);
    CHECK(state.attractor_visible.xmin == -34);
    press_key(&state, 'z');
    CHECK(state.attractor_visible.ymax == 32 - center);
    CHECK(check_pan(&state) == 0);
    right_button(&state, 100, 100, 1);
    right_button(&state, 100, 100, 0);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    CHECK(!state.flow_cache.samples && !state.flow_cache.trail && !state.flow_animating);
    CHECK(memcmp(&original, &fb->palette, sizeof(original)) == 0);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 93);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && state.flow_pending.kind == FRACTUS_FLOW_ROSSLER);
    CHECK(state.flow_pending.sigma == 0.2 && state.flow_pending.rho == 0.2 && state.flow_pending.beta == 5.7);
    click(&state, 393, 73);
    CHECK(fabs(state.flow_pending.sigma - 0.21) < 1e-8);
    click(&state, 358, 73);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_ROSSLER && state.flow_cache.samples);
    CHECK(state.lorenz_params.sigma == 10 && state.lorenz_params.kind == FRACTUS_FLOW_LORENZ);
    CHECK(state.zoom_history.count == 1 && state.attractor_visible.xmin < -5);
    size_t lit = 0;
    for (size_t i = 0; i < bytes; ++i) lit += fb->index_pixels[i] != 0;
    CHECK(lit > 1000 && lit < bytes / 2);
    double angle = state.flow_camera.rot_y;
    fractus_ui_begin_frame(&state.ui);
    state.ui.press_pending = state.ui.release_pending = 1;
    state.ui.press_event.buttons.left = state.ui.release_event.buttons.left = 1;
    state.ui.press_event.position = (fractus_point_i32){200, 200};
    state.ui.release_event.position = (fractus_point_i32){240, 230};
    fractus_app_dispatch(&state);
    CHECK(state.flow_camera.rot_y != angle && state.flow_cache.source.kind == FRACTUS_FLOW_ROSSLER);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    lit = 0;
    for (size_t i = 0; i < bytes; ++i) lit += fb->index_pixels[i] != 0;
    CHECK(lit == 13); /* Only the initial marker at 640x480. */
    press_key(&state, 'a');
    CHECK(!state.flow_animating);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(!state.flow_cache.samples);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 140);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_IKEDA);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.map[2].text, "6") == 0);
    click(&state, 358, 176);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D && state.zoom_history.count == 1);
    CHECK(state.ikeda_params.iterations == 100000 && state.henon_params.window.xmin == -0.7);
    CHECK(state.attractor_visible.ymin < -1 && state.attractor_visible.xmax > 1);
    CHECK(check_map_trail(&state) == 0);
    press_key(&state, 's');
    CHECK(state.zone_selection.active);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 164);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.map[3].text, "6") == 0);
    click(&state, 393, 176);
    CHECK(strcmp(state.attractor_fields.map[2].text, "-0.4950") == 0);
    click(&state, 358, 176);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D && state.zoom_history.count == 1);
    CHECK(state.gumowski_params.mu == -0.496 && state.ikeda_params.iterations == 100000);
    CHECK(state.attractor_visible.xmin < -12 && state.attractor_visible.xmax > 15);
    CHECK(check_map_trail(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 117);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_AIZAWA);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(state.flow_pending.kind == FRACTUS_FLOW_AIZAWA && state.flow_pending.d == 3.5);
    int32_t value_width;
    CHECK(fractus_font_measure_text(&state.fonts, FRACTUS_FONT_SMALL, "-10.00", &value_width, NULL) == FRACTUS_STATUS_OK);
    CHECK(value_width + 12 <= state.attractor_fields.flow.coefficients[0].bounds.width);
    for (int i = 0; i < 6; ++i) {
        fractus_rect_i32 row = state.attractor_fields.flow.coefficients[i].bounds;
        CHECK(row.x == state.attractor_fields.flow.dt.bounds.x && row.y == 63 + 26 * i);
    }
    CHECK(state.attractor_fields.flow.dt.bounds.y == 219);
    CHECK(state.attractor_fields.flow.iterations.bounds.y == 245);
    double previous_dt = state.flow_pending.dt;
    click(&state, 393, 229);
    CHECK(fabs(state.flow_pending.dt - previous_dt - 0.001) < 1e-8);
    click(&state, 358, 229);
    CHECK(fabs(state.flow_pending.dt - previous_dt) < 1e-8);
    click(&state, 399, 151);
    CHECK(fabs(state.flow_pending.d - 3.51) < 1e-8);
    click(&state, 370, 151);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_AIZAWA && state.flow_cache.samples);
    CHECK(state.attractor_visible.xmin < -1 && state.attractor_visible.xmax < 5);
    CHECK(state.rossler_params.beta == 5.7 && state.lorenz_params.sigma == 10);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(!state.flow_cache.samples && !state.flow_cache.trail);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 188);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_PETER_DE_JONG);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.map[4].text, "6") == 0);
    click(&state, 393, 202);
    CHECK(strcmp(state.attractor_fields.map[3].text, "-2.0900") == 0);
    click(&state, 358, 202);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D && state.zoom_history.count == 1);
    CHECK(state.dejong_params.d == -2.1 && state.dejong_params.iterations == 1000000);
    CHECK(check_map_trail(&state) == 0);
    CHECK(check_pan(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 212);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_PICKOVER);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.map[4].text, "6") == 0);
    click(&state, 393, 202);
    CHECK(strcmp(state.attractor_fields.map[3].text, "-0.3900") == 0);
    click(&state, 358, 202);
    click(&state, 358, 228);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D && state.zoom_history.count == 1);
    CHECK(state.pickover_params.d == -0.4 && state.pickover_params.iterations == 100000);
    CHECK(state.dejong_params.d == -2.1 && state.dejong_params.iterations == 1000000);
    CHECK(check_map_trail(&state) == 0);
    CHECK(check_pan(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 236);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_TINKERBELL);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.map[4].text, "6") == 0);
    click(&state, 393, 150);
    CHECK(strcmp(state.attractor_fields.map[1].text, "-0.6003") == 0);
    click(&state, 358, 150);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D && state.zoom_history.count == 1);
    CHECK(state.tinkerbell_params.b == -0.6013 && state.tinkerbell_params.iterations == 1000000);
    CHECK(state.pickover_params.d == -0.4 && state.pickover_params.iterations == 100000);
    CHECK(check_map_trail(&state) == 0);
    CHECK(check_pan(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 141);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_THOMAS);
    CHECK(strcmp(state.attractor_fields.flow.rho.text, "0.208186") == 0);
    click(&state, 393, 73);
    CHECK(strcmp(state.attractor_fields.flow.rho.text, "0.209186") == 0);
    click(&state, 358, 73);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_THOMAS && state.flow_cache.samples);
    CHECK(check_pan(&state) == 0);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 332);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY);
    CHECK(strcmp(state.attractor_fields.map[5].text, "3") == 0);
    click(&state, 393, 254);
    CHECK(strcmp(state.attractor_fields.map[5].text, "4") == 0);
    click(&state, 358, 254);
    click(&state, 358, 280);
    CHECK(strcmp(state.attractor_fields.map[6].text, "5") == 0);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D);
    CHECK(state.field_golubitsky_params.symmetry == 3 && state.field_golubitsky_params.iterations == 100000);
    CHECK(check_map_trail(&state) == 0);
    CHECK(check_pan(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 260);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_SVENSSON);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.map[4].text, "6") == 0);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D);
    CHECK(state.svensson_params.kind == FRACTUS_MAP_SVENSSON && state.svensson_params.iterations == 1000000);
    CHECK(state.svensson_params.b == 1.56 && state.svensson_params.d == -1.6);
    CHECK(check_map_trail(&state) == 0);
    CHECK(check_pan(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 284);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_LOZI);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.map[2].text, "6") == 0);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D);
    CHECK(state.lozi_params.kind == FRACTUS_MAP_LOZI && state.lozi_params.iterations == 1000000);
    CHECK(state.lozi_params.a == 1.7 && state.lozi_params.b == 0.5);
    CHECK(check_map_trail(&state) == 0);
    CHECK(check_pan(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 116);
    CHECK(strcmp(state.attractor_fields.map[0].text, "1.4000") == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 55, 284);
    CHECK(strcmp(state.attractor_fields.map[0].text, "1.7000") == 0);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 165);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_HALVORSEN);
    CHECK(strcmp(state.attractor_fields.flow.sigma.text, "1.40") == 0);
    click(&state, 393, 73);
    CHECK(strcmp(state.attractor_fields.flow.sigma.text, "1.41") == 0);
    click(&state, 358, 73);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_HALVORSEN && state.flow_cache.samples);
    CHECK(state.flow_cache.z_center < -3 && state.flow_cache.z_center > -4);
    CHECK(state.thomas_params.rho == 0.208186);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = state.ui.press_pending = state.ui.press_event.buttons.left = 1;
    state.ui.press_event.position = (fractus_point_i32){200, 200};
    state.ui.pointer_position = (fractus_point_i32){250, 220};
    fractus_app_dispatch(&state);
    CHECK(state.flow_dragging && state.flow_camera.rot_y != state.halvorsen_params.rot_y);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = 0;
    state.ui.release_pending = state.ui.release_event.buttons.left = 1;
    state.ui.release_event.position = state.ui.pointer_position;
    fractus_app_dispatch(&state);
    CHECK(check_pan(&state) == 0);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 189);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_CHUA);
    CHECK(strcmp(state.attractor_fields.flow.sigma.text, "15.60") == 0);
    click(&state, 393, 73);
    CHECK(strcmp(state.attractor_fields.flow.sigma.text, "15.70") == 0);
    click(&state, 358, 73);
    click(&state, 358, 99);
    CHECK(strcmp(state.attractor_fields.flow.rho.text, "27.90") == 0);
    click(&state, 393, 99);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_CHUA && state.flow_cache.samples);
    CHECK(state.attractor_visible.xmin < -2.2 && state.attractor_visible.xmax > 2.2);
    CHECK(check_pan(&state) == 0);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 308);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_DUFFING);
    CHECK(state.view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG && !state.attractor_fields.panel.manual);
    CHECK(strcmp(state.attractor_fields.map[4].text, "5") == 0);
    click(&state, 393, 176);
    CHECK(strcmp(state.attractor_fields.map[2].text, "1.0100") == 0);
    click(&state, 358, 176);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.view == FRACTUS_APP_VIEW_ATTRACTOR_2D);
    CHECK(state.duffing_params.kind == FRACTUS_MAP_DUFFING && state.duffing_params.iterations == 100000);
    CHECK(state.attractor_visible.xmin < -1.3 && state.attractor_visible.xmax > 1.3);
    CHECK(check_map_trail(&state) == 0);
    CHECK(check_pan(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    CHECK(!state.duffing_cache);
    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 308);
    CHECK(!state.attractor_fields.duffing_continuous);
    fractus_rect_i32 phase = state.attractor_fields.map[5].bounds;
    CHECK(phase.y + phase.height - 1 == state.attractor_fields.panel.bottom - 10);
    click(&state, 393, 347);
    CHECK(strcmp(state.attractor_fields.map[5].text, "0.00") == 0);
    click(&state, 393, 346);
    CHECK(strcmp(state.attractor_fields.map[5].text, "1.00") == 0);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.duffing_cache && state.duffing_phase == 1);
    press_key(&state, 'p');
    CHECK(state.phase_animating);
    state.phase_last_ms -= 100;
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.duffing_phase == 6.625 && state.duffing_params.phase_deg == 1);
    press_key(&state, 'P');
    CHECK(!state.phase_animating);
    press_key(&state, 'a');
    CHECK(state.map_animating);
    press_key(&state, 'P');
    CHECK(!state.map_animating && !state.map_trail && state.phase_animating);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(!state.phase_animating && !state.duffing_cache);
    state.view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
    click(&state, 55, 308);
    click(&state, 300, 311);
    CHECK(state.attractor_fields.duffing_continuous);
    click(&state, 180, 311);
    CHECK(!state.attractor_fields.duffing_continuous);
    click(&state, 300, 311);
    click(&state, 260, 392);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.duffing_params.continuous && !state.duffing_cache && state.duffing_phase == 1);
    CHECK(check_map_trail(&state) == 0);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 285);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F);
    CHECK(state.flow_pending.kind == FRACTUS_FLOW_SPROTT_F && state.flow_pending.sigma == 0.5);
    click(&state, 588, 287);
    CHECK(state.flow_pending.projection == FRACTUS_FLOW_PROJECTION_CUSTOM);
    CHECK(state.flow_pending.rot_x == 45 && state.flow_pending.rot_y == 15 && state.flow_pending.rot_z == 0);
    state.flow_pending.rot_z = 23;
    click(&state, 498, 287);
    click(&state, 588, 287);
    CHECK(state.flow_pending.rot_x == 45 && state.flow_pending.rot_y == 15 && state.flow_pending.rot_z == 23);
    click(&state, 448, 287);
    click(&state, 393, 73);
    click(&state, 393, 73);
    CHECK(state.flow_pending.sigma == 0.51);
    click(&state, 358, 73);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_SPROTT_F && state.flow_cache.samples);
    CHECK(state.sprott_f_params.sigma == 0.5 && state.flow_cache.z_center > 2 && state.flow_cache.z_center < 3);
    CHECK(check_pan(&state) == 0);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 261);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_DADRAS);
    CHECK(state.flow_pending.kind == FRACTUS_FLOW_DADRAS && state.flow_pending.e == 9);
    CHECK(state.flow_pending.projection == FRACTUS_FLOW_PROJECTION_CUSTOM &&
        state.flow_pending.rot_x == 25 && state.flow_pending.rot_y == -25);
    click(&state, 399, 177);
    CHECK(fabs(state.flow_pending.e - 9.01) < 1e-8);
    click(&state, 370, 177);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_DADRAS && state.flow_cache.samples);
    CHECK(state.dadras_params.beta == 1.7 && state.dadras_params.d == 2 && state.dadras_params.e == 9);
    CHECK(state.attractor_visible.xmin < -1 && state.attractor_visible.xmax > 1);
    CHECK(check_pan(&state) == 0);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 237);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_CHEN);
    CHECK(state.flow_pending.kind == FRACTUS_FLOW_CHEN && state.flow_pending.beta == 28);
    click(&state, 393, 125);
    CHECK(state.flow_pending.beta > 28);
    click(&state, 358, 125);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_CHEN && state.flow_cache.samples);
    CHECK(state.chen_params.sigma == 35 && state.chen_params.rho == 3 && state.chen_params.beta == 28);
    CHECK(state.chen_params.dt == 0.005 && state.chen_params.iterations == 30000);
    CHECK(check_pan(&state) == 0);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    state.view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
    click(&state, 55, 213);
    CHECK(state.attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_DUFFING_3D);
    CHECK(state.flow_pending.kind == FRACTUS_FLOW_DUFFING && state.flow_pending.e == 0);
    CHECK(fractus_font_measure_text(&state.fonts, FRACTUS_FONT_SMALL, "-2.00", &value_width, NULL) == FRACTUS_STATUS_OK);
    CHECK(value_width + 12 <= state.attractor_fields.flow.coefficients[3].bounds.width);
    const char *duffing_labels[] = {"Amortiguación (0-1)", "Amplitud (0-2)", "Frecuencia angular (0.5-2)",
        "Coeficiente lineal (-2-2)", "Fase inicial (0-360)"};
    for (int i = 0; i < 5; ++i) {
        fractus_rect_i32 row = state.attractor_fields.flow.coefficients[i].bounds;
        CHECK(fractus_font_measure_text(&state.fonts, FRACTUS_FONT_SMALL, duffing_labels[i], &value_width, NULL) == FRACTUS_STATUS_OK);
        CHECK(149 + value_width + 5 <= row.x && row.y == 63 + 26 * i);
    }
    CHECK(state.attractor_fields.flow.dt.bounds.y == 193);
    CHECK(state.attractor_fields.flow.iterations.bounds.y == 219);
    click(&state, 376, 73);
    click(&state, 380, 73);
    CHECK(strcmp(state.attractor_fields.flow.coefficients[0].text, "0.20") == 0);
    click(&state, 381, 73);
    CHECK(strcmp(state.attractor_fields.flow.coefficients[0].text, "0.21") == 0);
    click(&state, 346, 73);
    CHECK(strcmp(state.attractor_fields.flow.coefficients[0].text, "0.20") == 0);
    click(&state, 393, 177);
    CHECK(state.flow_pending.e == 1);
    click(&state, 358, 177);
    click(&state, 260, 443);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.flow_camera.kind == FRACTUS_FLOW_DUFFING && state.flow_cache.samples);
    CHECK(state.duffing_params.continuous && state.duffing_params.phase_deg == 1);
    CHECK(state.duffing_3d_params.e == 0 && state.duffing_3d_params.iterations == 10000);
    CHECK(check_pan(&state) == 0);
    press_key(&state, 'a');
    CHECK(state.flow_animating && state.flow_cache.trail);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);

    fractus_framebuffer_shutdown(&state.zone_overlay_framebuffer);
    fractus_font_library_shutdown(&state.fonts);
    fractus_ui_shutdown(&state.ui);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
