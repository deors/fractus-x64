#include "app/dispatch.h"
#include <stdio.h>
#include <string.h>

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

int main(void)
{
    static fractus_app_state state;
    fractus_size_u32 size = {640, 480};
    CHECK(fractus_app_buffers_init(&state.core, size) == FRACTUS_STATUS_OK);
    CHECK(fractus_ui_init(&state.ui, size) == FRACTUS_STATUS_OK);
    CHECK(fractus_font_library_load_archive(&state.fonts, FRACTUS_FONT_PATH) == FRACTUS_STATUS_OK);
    CHECK(fractus_config_init_default(&state.config) == FRACTUS_STATUS_OK);
    state.view = FRACTUS_APP_VIEW_MAIN_MENU;
    state.running = 1;

    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU);
    click(&state, 55, 325); /* Reserved tenth row. */
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU);
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU);
    fractus_curve_dialog *d = &state.curves;
    for (int i = 0; i < FRACTUS_CURVE_COUNT; ++i) {
        click(&state, 55, 109 + 24*i);
        CHECK(state.view == FRACTUS_APP_VIEW_CURVES_CONFIG && (int)d->model == i);
        CHECK(!d->panel.manual && d->draft.width == 1 && d->draft.level > 0);
        CHECK((d->draft.projection == FRACTUS_FLOW_PROJECTION_CUSTOM) == (i == FRACTUS_CURVE_HILBERT_3D));
        click(&state, 380, 405);
        CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && !d->saved[i].level);
    }

    click(&state, 55, 109);
    click(&state, 305, 113);
    CHECK(d->fields[0].editing);
    strcpy(d->fields[0].text, "99");
    press_key(&state, FRACTUS_PLATFORM_KEY_RETURN);
    CHECK(d->draft.level == 24 && !strcmp(d->fields[0].text, "24"));
    click(&state, 305, 113);
    strcpy(d->fields[0].text, "4");
    press_key(&state, FRACTUS_PLATFORM_KEY_RETURN);
    click(&state, 392, 113);
    click(&state, 392, 139);
    CHECK(d->draft.level == 5 && d->draft.width == 2);
    click(&state, 450, 138);
    CHECK(d->panel.manual);
    strcpy(d->panel.limits[0].text, "2");
    click(&state, 260, 405);
    CHECK(d->panel.error && state.view == FRACTUS_APP_VIEW_CURVES_CONFIG);
    strcpy(d->panel.limits[0].text, "-0.5");
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    CHECK(state.attractor_visible.xmin == -0.5);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, 'm');
    press_key(&state, 's');
    CHECK(state.zone_selection.active);
    click(&state, 50, 50);
    click(&state, 250, 200);
    CHECK(!state.zone_selection.active && state.zoom_history.count == 2);
    press_key(&state, 'x');
    CHECK(state.attractor_visible.xmin == -0.5);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    click(&state, 100, 260);
    CHECK(d->saved[0].window.enabled && d->saved[0].window.xmin == -0.5);
    click(&state, 55, 109);
    CHECK(d->panel.manual && d->draft.width == 2 && d->draft.level == 5);
    click(&state, 357, 113);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && d->saved[0].level == 5);

    click(&state, 55, 133);
    CHECK(d->model == FRACTUS_CURVE_TRIANGLE && d->panel.show_zoom_help && !d->panel.manual);
    CHECK(d->draft.level == 6 && d->draft.width == 1);
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    CHECK(state.attractor_visible.ymax > 0.75 && state.attractor_visible.ymax < 1);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && d->saved[0].level == 5);

    click(&state, 55, 157);
    CHECK(d->model == FRACTUS_CURVE_CARPET && d->panel.show_zoom_help && !d->panel.manual);
    CHECK(d->draft.level == 4 && d->draft.width == 1);
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    CHECK(state.attractor_visible.ymax > 1 && state.attractor_visible.ymax < 1.2);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && d->saved[FRACTUS_CURVE_TRIANGLE].level == 6);

    click(&state, 55, 181);
    CHECK(d->model == FRACTUS_CURVE_DRAGON && d->panel.show_zoom_help && d->draft.level == 12);
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && d->saved[FRACTUS_CURVE_DRAGON].level == 12);

    click(&state, 55, 205);
    CHECK(d->model == FRACTUS_CURVE_PEANO && d->panel.show_zoom_help && d->draft.level == 3);
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && d->saved[FRACTUS_CURVE_PEANO].level == 3);

    click(&state, 55, 277);
    CHECK(d->model == FRACTUS_CURVE_GOSPER && d->panel.show_zoom_help && d->draft.level == 4);
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && d->saved[FRACTUS_CURVE_GOSPER].level == 4);

    click(&state, 55, 301);
    CHECK(d->model == FRACTUS_CURVE_LEVY && d->panel.show_zoom_help && d->draft.level == 12);
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && d->saved[FRACTUS_CURVE_LEVY].level == 12);

    click(&state, 55, 229);
    CHECK(d->model == FRACTUS_CURVE_HILBERT && d->panel.show_zoom_help && d->draft.level == 5);
    click(&state, 260, 405);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU && d->saved[FRACTUS_CURVE_HILBERT].level == 5);

    click(&state, 55, 253);
    CHECK(!d->panel.error_in_footer);
    CHECK(d->panel.limits[3].bounds.y + d->panel.limits[3].bounds.height <=
        d->panel.bottom - 68 - 8 - 10 - state.fonts.faces[FRACTUS_FONT_SMALL].glyph_height);
    click(&state, 292, 243);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_XY && d->draft.angles[0] == 90);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.right = state.ui.press_pending = state.ui.press_event.buttons.right = 1;
    state.ui.press_event.position = (fractus_point_i32){245, 355};
    state.ui.pointer_position = (fractus_point_i32){265, 355};
    fractus_app_dispatch(&state);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_CUSTOM && d->draft.angles[2] == 30);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.right = 0;
    state.ui.release_pending = state.ui.release_event.buttons.right = 1;
    fractus_app_dispatch(&state);
    click(&state, 260, 405);
    CHECK(d->saved[FRACTUS_CURVE_HILBERT_3D].angles[2] == 30);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVE && state.flow_camera.rot_z == 30);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.present_is_drawing && state.zoom_history.count == 1);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = state.ui.press_pending = state.ui.press_event.buttons.left = 1;
    state.ui.press_event.position = (fractus_point_i32){100, 100};
    state.ui.pointer_position = (fractus_point_i32){130, 120};
    fractus_app_dispatch(&state);
    CHECK(state.flow_camera.rot_y != 0 && state.flow_camera.rot_x != 90 && state.flow_camera.rot_z == 30);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = 0;
    state.ui.release_pending = state.ui.release_event.buttons.left = 1;
    state.ui.release_event.position = state.ui.pointer_position;
    fractus_app_dispatch(&state);
    press_key(&state, 'm');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state, 100, 260);
    CHECK(state.view == FRACTUS_APP_VIEW_CURVES_MENU);
    press_key(&state, FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU && state.running);
    fractus_framebuffer_shutdown(&state.zone_overlay_framebuffer);
    fractus_font_library_shutdown(&state.fonts);
    fractus_ui_shutdown(&state.ui);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
