#include <stdlib.h>
#include <math.h>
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
    CHECK(fractus_fern_points(2) == 100 && fractus_fern_points(8) == 100000000);
    CHECK(fractus_fern_points(12) == 1000000000000ULL && !fractus_fern_points(13));
    click(&state,100,180);
    CHECK(state.view == FRACTUS_APP_VIEW_FERN_MENU);
    click(&state,260,397);
    CHECK(state.view == FRACTUS_APP_VIEW_FERN_MENU);
    click(&state,70,119);
    CHECK(state.view == FRACTUS_APP_VIEW_FERN_CONFIG);
    fractus_fern_dialog *d = &state.ferns;
    click(&state,70,143);
    CHECK(d->draft.model == FERN_BARNSLEY);
    for (int i = 0; i < 7; ++i) click(&state,395,119);
    CHECK(d->draft.exponent == 12);
    for (int i = 0; i < 7; ++i) click(&state,355,119);
    click(&state,395,165);
    click(&state,355,191);
    click(&state,395,217);
    click(&state,395,243);
    CHECK(d->draft.angle == 91);
    CHECK(d->draft.exponent == 5 && d->draft.seed == 2 && d->draft.bend == -1 && d->draft.width_percent == 101);
    click(&state,65,293);
    CHECK(d->draft.palette == FERN_MAPS);
    click(&state,65,317);
    CHECK(d->draft.palette == FERN_DEPTH);
    click(&state,460,143);
    CHECK(d->panel.manual);
    strcpy(d->panel.limits[0].text,"5");
    click(&state,260,397);
    CHECK(d->panel.error && state.view == FRACTUS_APP_VIEW_FERN_CONFIG);
    click(&state,460,119);
    CHECK(!d->panel.manual);
    click(&state,260,397);
    CHECK(state.view == FRACTUS_APP_VIEW_FERN);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
    CHECK(state.attractor_visible.enabled && state.attractor_visible.ymax > 9);
    press_key(&state,'m');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    click(&state,100,180);
    click(&state,70,119);
    CHECK(d->draft.angle == 91 && d->draft.seed == 2 && d->draft.bend == -1);
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_FERN_MENU);
    const int models[] = {FERN_BARNSLEY,FERN_MODIFIED,FERN_CULCITA,FERN_FISHBONE,FERN_CYCLOSORUS};
    CHECK(FERN_BARNSLEY == 0 && FERN_CYCLOSORUS == 1);
    for (int i = 1; i < (int)(sizeof models/sizeof models[0]); ++i) {
        click(&state,70,119+24*i);
        CHECK(state.view == FRACTUS_APP_VIEW_FERN_CONFIG && d->draft.model == models[i] && d->draft.seed == 1);
        click(&state,70,119);
        CHECK(d->draft.model == models[i]);
        click(&state,70,119+24*i);
        CHECK(state.view == FRACTUS_APP_VIEW_FERN_MENU);
    }
    CHECK(state.view == FRACTUS_APP_VIEW_FERN_MENU);
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);

    fractus_framebuffer *fb = &state.core.drawing_framebuffer;
    size_t bytes = fb->pitch_pixels*fb->size.height;
    uint8_t *copy = malloc(bytes);
    CHECK(copy);
    for (int model = 0; model < FERN_COUNT; ++model) {
        unsigned weight = 0;
        for (int i = 0; i < 4; ++i) weight += fractus_fern_maps[model][i].weight;
        CHECK(weight == 100);
        fractus_fern_params p = fractus_fern_preset(model);
        CHECK(p.angle == (model == FERN_FISHBONE ? 60 : 90) && p.bend == (model == FERN_FISHBONE ? 20 : 0));
        fractus_affine_map maps[4];
        p.bend = 25;
        fractus_fern_transforms(&p,maps);
        CHECK(maps[1].b == fractus_fern_maps[model][1].b+.025);
        CHECK(maps[1].c == fractus_fern_maps[model][1].c-.025);
        p = fractus_fern_preset(model);
        p.angle = 90;
        fractus_attractor_window visible;
        CHECK(fractus_render_fern(fb,&p,NULL,&visible) == FRACTUS_STATUS_OK);
        CHECK(fractus_attractor_window_valid(&visible));
        size_t lit = 0;
        for (size_t j=0; j<bytes; ++j) lit += fb->index_pixels[j] != 0;
        CHECK(lit > 10000 && lit < bytes/2);
        memcpy(copy,fb->index_pixels,bytes);
        p.angle = 270;
        fractus_attractor_window inverted;
        CHECK(fractus_render_fern(fb,&p,NULL,&inverted) == FRACTUS_STATUS_OK);
        CHECK(inverted.ymin == -visible.ymax && inverted.xmax == -visible.xmin);
        for (size_t y=0; y<fb->size.height; ++y)
            for (size_t x=0; x<fb->size.width; ++x)
                CHECK(copy[y*fb->pitch_pixels+x] ==
                    fb->index_pixels[(fb->size.height-1-y)*fb->pitch_pixels+fb->size.width-1-x]);
        p.angle = 90;
        p.window = visible;
        CHECK(fractus_render_fern(fb,&p,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(!memcmp(copy,fb->index_pixels,bytes));
        p.palette = FERN_DEPTH;
        CHECK(fractus_render_fern(fb,&p,NULL,NULL) == FRACTUS_STATUS_OK);
        unsigned levels[8] = {0};
        for (size_t j=0; j<bytes; ++j) {
            CHECK((copy[j] == 0) == (fb->index_pixels[j] == 0));
            unsigned depth = (unsigned)fb->index_pixels[j]-16;
            if (depth < 8) levels[depth]++;
        }
        for (int j=0; j<8; ++j) CHECK(levels[j] > 0);
        p.palette = FERN_NATURAL;
        ++p.seed;
        CHECK(fractus_render_fern(fb,&p,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(memcmp(copy,fb->index_pixels,bytes));
        p.palette = FERN_FRACTUS;
        p.bend = -15;
        fractus_palette palette = fb->palette;
        CHECK(fractus_render_fern(fb,&p,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(!memcmp(&palette,&fb->palette,sizeof palette));
        p.palette = FERN_DEPTH;
        p.angle = 32;
        p.exponent = 12;
        fractus_graphic_metadata saved = {.kind=FRACTUS_GRAPHIC_KIND_FERN,.width=640,.height=480,.params.fern=p},loaded;
        CHECK(fractus_graphic_metadata_save_json("test_fern.json",&saved) == FRACTUS_STATUS_OK);
        char json[4096];
        FILE *file = fopen("test_fern.json","r");
        CHECK(file);
        size_t length = fread(json,1,sizeof json-1,file);
        json[length] = 0;
        fclose(file);
        CHECK(strstr(json,"\"credit\"") && strstr(json,fractus_fern_sources[model]));
        CHECK((strstr(json,"\"source\": \"https://en.wikipedia.org/wiki/Barnsley_fern\"") != NULL)
            == (model == FERN_BARNSLEY || model == FERN_CYCLOSORUS));
        CHECK(strstr(json,fractus_fern_names[model]) && strstr(json,fractus_fern_credit(model)));
        CHECK(fractus_graphic_metadata_load_json("test_fern.json",&loaded) == FRACTUS_STATUS_OK);
        CHECK(loaded.kind == saved.kind && loaded.params.fern.model == model && loaded.params.fern.bend == -15);
        CHECK(loaded.params.fern.palette == FERN_DEPTH && loaded.params.fern.exponent == 12);
        CHECK(loaded.params.fern.seed == p.seed && loaded.params.fern.window.enabled);
        CHECK(loaded.params.fern.angle == 32);
        char *angle = strstr(json,"\"initial_angle\"");
        CHECK(angle && strchr(angle,','));
        file = fopen("test_fern.json","w");
        CHECK(file);
        *angle = 0;
        fputs(json,file);
        fputs(strchr(angle+1,',')+1,file);
        fclose(file);
        CHECK(fractus_graphic_metadata_load_json("test_fern.json",&loaded) == FRACTUS_STATUS_OK);
        CHECK(loaded.params.fern.angle == 90);
        remove("test_fern.json");
        fractus_render_progress stop = {cancel_render,NULL};
        CHECK(fractus_render_fern(fb,&p,&stop,NULL) == FRACTUS_STATUS_CANCELLED);
        p.bend = 101;
        CHECK(!fractus_fern_valid(&p));
    }
    free(copy);
    fractus_framebuffer_shutdown(&state.zone_overlay_framebuffer);
    fractus_font_library_shutdown(&state.fonts);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
