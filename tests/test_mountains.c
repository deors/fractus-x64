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

static int cancel_render(void *user, uint32_t done, uint32_t total)
{
    (void)user;
    (void)done;
    (void)total;
    return 1;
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


    click(&state,100,200);
    CHECK(state.view == FRACTUS_APP_VIEW_MOUNTAIN_CONFIG);
    fractus_mountain_dialog *d = &state.mountains;
    CHECK(d->draft.level == 10 && d->draft.mode == FRACTUS_TERRAIN_LIT);
    fractus_ui_numeric_field_init_int(&d->fields[0],d->fields[0].bounds,587523,0,999999);
    click(&state,100,69);
    CHECK(d->draft.mode == FRACTUS_TERRAIN_MAP);
    click(&state,460,97);
    CHECK(d->panel.manual);
    const fractus_framebuffer *dialog_fb = &state.core.ui_framebuffer;
    for (int y = FRACTUS_PROJECTION_TOP; y <= FRACTUS_PROJECTION_BOTTOM; ++y)
        for (int x = 428; x <= 618; ++x)
            CHECK(dialog_fb->index_pixels[y * dialog_fb->pitch_pixels + x] == 8);
    click(&state,460,72);
    CHECK(!d->panel.manual);
    for (int i = 0; i < 9; ++i) {
        CHECK(d->fields[i].bounds.width == 48);
        CHECK(d->fields[i].bounds.height == 20);
        if (i != 0 && i != 6)
            CHECK(d->fields[i].bounds.y == d->fields[i-1].bounds.y + 26);
    }
    click(&state,376,177);
    click(&state,380,177);
    CHECK(d->draft.sea == 25);
    click(&state,381,177);
    CHECK(d->draft.sea == 26);
    click(&state,346,177);
    CHECK(d->draft.sea == 25);
    click(&state,369,203);
    CHECK(d->draft.snow == 79);
    click(&state,100,151);
    click(&state,498,287);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_XY && d->draft.angles[0] == 90);
    click(&state,538,287);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_YZ && d->draft.angles[1] == -90);
    click(&state,588,287);
    CHECK(d->draft.angles[0] == 35 && d->draft.angles[1] == 30);
    strcpy(d->fields[6].text,"-12.5");
    strcpy(d->fields[7].text,"17");
    strcpy(d->fields[8].text,"49");
    click(&state,448,287);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_XZ && d->draft.angles[0] == 0);
    click(&state,498,287);
    click(&state,588,287);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_CUSTOM &&
        d->draft.angles[0] == -12.5 && d->draft.angles[1] == 17 && d->draft.angles[2] == 49);
    click(&state,349,99);
    CHECK(d->draft.mode == FRACTUS_TERRAIN_LIT && d->draft.level == 9);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    click(&state,260,443);
    CHECK(state.view == FRACTUS_APP_VIEW_MOUNTAINS);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1 && d->terrain.heights);
    fractus_framebuffer *fb = &state.core.drawing_framebuffer;
    float *original = d->terrain.heights;
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = state.ui.press_pending = state.ui.press_event.buttons.left = 1;
    state.ui.press_event.position = (fractus_point_i32){100,100};
    state.ui.pointer_position = (fractus_point_i32){130,120};
    fractus_app_dispatch(&state);
    CHECK(state.flow_camera.rot_y != 17 && state.flow_dragging);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = 0;
    state.ui.release_pending = state.ui.release_event.buttons.left = 1;
    state.ui.release_event.position = state.ui.pointer_position;
    fractus_app_dispatch(&state);
    CHECK(!state.flow_dragging && d->terrain.heights == original);
    press_key(&state,'m');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    click(&state,100,200);
    CHECK(d->draft.level == 9 && d->draft.seed == d->saved.seed);
    click(&state,380,443);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);

    fractus_mountain_params p = d->saved;
    p.window = (fractus_attractor_window){1,-1,1,-1,1};
    p.natural = 0;
    fractus_palette palette = fb->palette;
    for (int i = 0; i <= FRACTUS_TERRAIN_LIT; ++i) {
        p.mode = i;
        CHECK(fractus_render_mountains(fb,&p,&d->terrain,0,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(original == d->terrain.heights && !memcmp(&palette,&fb->palette,sizeof palette));
        CHECK(fb->index_pixels[(fb->size.height/2)*fb->pitch_pixels+fb->size.width/2] || i == FRACTUS_TERRAIN_WIRE);
    }
    p.mode = FRACTUS_TERRAIN_LIT;
    const char *path = "test_mountains.json";
    fractus_graphic_metadata saved = {.kind=FRACTUS_GRAPHIC_KIND_MOUNTAINS,.width=640,.height=480,.params.mountains=p}, loaded;
    CHECK(fractus_graphic_metadata_save_json(path,&saved) == FRACTUS_STATUS_OK);
    CHECK(fractus_graphic_metadata_load_json(path,&loaded) == FRACTUS_STATUS_OK);
    CHECK(loaded.kind == saved.kind && loaded.params.mountains.seed == p.seed &&
        loaded.params.mountains.height == p.height && loaded.params.mountains.window.xmin == -1 &&
        loaded.params.mountains.projection == p.projection && loaded.params.mountains.angles[0] == p.angles[0] && loaded.params.mountains.mode == p.mode);
    saved.params.mountains.level = 13;
    CHECK(fractus_graphic_metadata_save_json(path,&saved) == FRACTUS_STATUS_OK);
    CHECK(fractus_graphic_metadata_load_json(path,&loaded) == FRACTUS_STATUS_INVALID_ARGUMENT);
    remove(path);
    float sample = original[100];
    p.seed++;
    fractus_render_progress stop = {cancel_render,NULL};
    CHECK(fractus_render_mountains(fb,&p,&d->terrain,0,&stop,NULL) == FRACTUS_STATUS_CANCELLED);
    CHECK(d->terrain.heights == original && d->terrain.heights[100] == sample);
    p.mode = FRACTUS_TERRAIN_MAP;
    CHECK(fractus_render_mountains(fb,&p,&d->terrain,0,NULL,NULL) == FRACTUS_STATUS_OK);
    CHECK(d->terrain.heights[100] != sample);
    p.seed--;
    CHECK(fractus_render_mountains(fb,&p,&d->terrain,0,NULL,NULL) == FRACTUS_STATUS_OK);
    CHECK(d->terrain.heights[100] == sample);
    p.level = 3;
    CHECK(fractus_render_mountains(fb,&p,&d->terrain,0,NULL,NULL) == FRACTUS_STATUS_INVALID_ARGUMENT);
    fractus_terrain_clear(&d->terrain);
    fractus_framebuffer_shutdown(&state.zone_overlay_framebuffer);
    fractus_font_library_shutdown(&state.fonts);
    fractus_ui_shutdown(&state.ui);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
