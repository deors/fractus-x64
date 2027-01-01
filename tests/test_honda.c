#include <stdlib.h>
#include <math.h>
#include "app/dispatch.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Line %d: %s\n", __LINE__, #expr); return 1; } } while (0)

static size_t leaf_pixels(const fractus_framebuffer *fb)
{
    size_t count = 0;
    for (unsigned y = 0; y < fb->size.height; ++y)
        for (unsigned x = 0; x < fb->size.width; ++x)
            count += fb->index_pixels[y*fb->pitch_pixels+x] >= 16+12*16;
    return count;
}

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


    click(&state,100,140);
    CHECK(state.view == FRACTUS_APP_VIEW_HONDA_MENU);
    click(&state,260,448);
    click(&state,395,68);
    CHECK(state.view == FRACTUS_APP_VIEW_HONDA_MENU);
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    click(&state,100,140);
    click(&state,75,68);
    CHECK(state.view == FRACTUS_APP_VIEW_HONDA_CONFIG);
    fractus_honda_dialog *d = &state.honda;
    CHECK(d->draft.level == 12 && d->draft.model == HONDA_SYMMETRIC);
    click(&state,395,68);
    CHECK(d->draft.level == 13 && state.running);
    click(&state,460,92);
    CHECK(d->panel.manual);
    click(&state,460,68);
    CHECK(!d->panel.manual);
    click(&state,75,68);
    CHECK(state.view == FRACTUS_APP_VIEW_HONDA_MENU);
    for (int i = 0; i < HONDA_COUNT; ++i) {
        click(&state,75,68+24*i);
        CHECK(state.view == FRACTUS_APP_VIEW_HONDA_CONFIG && d->draft.model == i);
        click(&state,75,68+24*((i+1)%HONDA_COUNT));
        CHECK(state.running && state.view == FRACTUS_APP_VIEW_HONDA_CONFIG && d->draft.model == i);
        press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
        CHECK(state.view == FRACTUS_APP_VIEW_HONDA_MENU);
        click(&state,260,448);
        CHECK(state.view == FRACTUS_APP_VIEW_HONDA_MENU);
    }
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    click(&state,100,140);
    click(&state,75,164);
    CHECK(d->draft.model == HONDA_SYMPODIAL);
    click(&state,498,287);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_XY && d->draft.rotation[0] == 90);
    click(&state,538,287);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_YZ && d->draft.rotation[1] == -90);
    click(&state,448,287);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_XZ && d->draft.rotation[1] == 0);
    click(&state,588,287);
    CHECK(d->draft.projection == FRACTUS_FLOW_PROJECTION_CUSTOM &&
        d->draft.rotation[0] == 15 && d->draft.rotation[1] == 25);
    strcpy(d->fields[11].text,"-12.5");
    strcpy(d->fields[12].text,"0");
    strcpy(d->fields[13].text,"47");
    click(&state,498,287);
    click(&state,448,287);
    click(&state,588,287);
    CHECK(d->draft.rotation[0] == -12.5 && d->draft.rotation[1] == 0 && d->draft.rotation[2] == 47);
    CHECK(!d->draft.leaves && d->draft.growth == 1);
    CHECK(d->draft.palette == HONDA_SUMMER);
    const int colors[] = {HONDA_SPRING,HONDA_SUMMER,HONDA_AUTUMN,HONDA_WINTER,HONDA_SEASONS,HONDA_GENERATIONS,HONDA_FRACTUS};
    for (int i = 0; i < HONDA_PALETTE_COUNT; ++i) {
        click(&state,65,241+24*i);
        CHECK(d->draft.palette == colors[i] && !d->draft.leaves);
    }
    click(&state,65,289);
    click(&state,250,374);
    CHECK(d->draft.leaves == HONDA_LANCEOLATE);
    click(&state,310,374);
    CHECK(d->draft.leaves == HONDA_OVAL);
    click(&state,190,374);
    CHECK(!d->draft.leaves);
    click(&state,370,374);
    CHECK(d->draft.leaves == HONDA_LOBED && d->draft.palette == HONDA_AUTUMN);
    CHECK(d->draft.branching == 100 && !d->draft.termination);
    click(&state,355,250);
    click(&state,395,276);
    CHECK(d->draft.branching == 99 && d->draft.termination == 1);
    click(&state,395,250);
    click(&state,355,276);
    click(&state,395,224);
    CHECK(d->draft.variation == 1 && state.running);
    click(&state,260,448);
    CHECK(state.view == FRACTUS_APP_VIEW_HONDA);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1 && d->cache.branches);
    fractus_framebuffer *fb = &state.core.drawing_framebuffer;
    struct honda_branch *original = d->cache.branches;
    fractus_attractor_window initial = state.attractor_visible;
    press_key(&state,'a');
    CHECK(d->growing && d->draft.growth < .1);
    d->last_growth_ms -= 3200;
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(d->draft.growth >= .4 && d->draft.growth < .6);
    press_key(&state,'A');
    double paused = d->draft.growth;
    CHECK(!d->growing);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(d->draft.growth == paused);
    press_key(&state,'a');
    CHECK(d->growing && d->draft.growth >= paused);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = state.ui.press_pending = state.ui.press_event.buttons.left = 1;
    state.ui.press_event.position = (fractus_point_i32){100,100};
    state.ui.pointer_position = (fractus_point_i32){130,120};
    fractus_app_dispatch(&state);
    CHECK(state.flow_camera.rot_y != 25 && state.flow_dragging);
    fractus_ui_begin_frame(&state.ui);
    state.ui.buttons_down.left = 0;
    state.ui.release_pending = state.ui.release_event.buttons.left = 1;
    state.ui.release_event.position = state.ui.pointer_position;
    fractus_app_dispatch(&state);
    CHECK(!state.flow_dragging && d->cache.branches == original);
    d->last_growth_ms -= 8000;
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(!d->growing && d->draft.growth == 1 && d->cache.branches == original);
    CHECK(state.attractor_visible.xmin == initial.xmin && state.attractor_visible.ymax == initial.ymax);
    press_key(&state,'A');
    CHECK(d->growing && d->draft.growth < .1);
    press_key(&state,'m');
    CHECK(state.graphic_metadata_panel_visible);
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    click(&state,100,140);
    CHECK(state.view == FRACTUS_APP_VIEW_HONDA_MENU);
    click(&state,75,164);
    CHECK(d->draft.variation == 1 && d->draft.model == HONDA_SYMPODIAL);
    CHECK(d->draft.leaves == HONDA_LOBED && d->draft.palette == HONDA_AUTUMN);
    CHECK(!d->growing && d->draft.growth == 1);
    click(&state,65,337);
    click(&state,260,448);
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(d->draft.palette == HONDA_SEASONS && !d->cycling_seasons);
    fractus_palette spring = fb->palette;
    press_key(&state,'a');
    CHECK(d->draft.growth < .1 && !d->cycling_seasons);
    d->last_growth_ms -= 8000;
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(d->cycling_seasons && d->draft.growth == 1 && d->draft.season_phase == 0);
    CHECK(!memcmp(&spring,&fb->palette,sizeof spring));
    fb->pixels_dirty = fb->palette_dirty = 0;
    d->last_growth_ms -= 2000;
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(!fb->pixels_dirty && fb->palette_dirty && memcmp(&spring,&fb->palette,sizeof spring));
    press_key(&state,'a');
    double phase = d->draft.season_phase;
    CHECK(!d->growing && phase >= .5 && phase < .6);
    press_key(&state,'a');
    CHECK(d->growing && d->draft.growth == 1 && d->draft.season_phase == phase);
    d->last_growth_ms -= 10400;
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(d->cycling_seasons && d->draft.growth == 1 && !leaf_pixels(fb));
    d->last_growth_ms -= 4100;
    fractus_ui_begin_frame(&state.ui);
    fractus_app_dispatch(&state);
    CHECK(d->cycling_seasons && d->draft.season_phase < .4 && d->draft.growth == 1 && leaf_pixels(fb));
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    click(&state,100,140);
    click(&state,75,164);
    CHECK(!d->cycling_seasons && d->draft.season_phase == 0);
    click(&state,380,448);
    CHECK(state.view == FRACTUS_APP_VIEW_HONDA_MENU);
    click(&state,380,448);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);

    size_t bytes = fb->pitch_pixels*fb->size.height;
    uint8_t *copy = malloc(bytes);
    CHECK(copy);
    for (int i = 0; i < HONDA_COUNT; ++i) {
        fractus_honda_params p = fractus_honda_preset(i);
        fractus_attractor_window visible;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,&visible) == FRACTUS_STATUS_OK);
        CHECK(visible.enabled && fractus_attractor_window_valid(&visible));
        size_t lit = 0;
        for (size_t j = 0; j < bytes; ++j) lit += fb->index_pixels[j] != 0;
        CHECK(lit > 500 && lit < bytes/2);
        p.leaves = HONDA_LANCEOLATE;
        p.growth = 0;
        original = d->cache.branches;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        for (size_t j = 0; j < bytes; ++j) CHECK(!fb->index_pixels[j]);
        p.growth = .8;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        memcpy(copy,fb->index_pixels,bytes);
        p.growth = 1;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(original == d->cache.branches && memcmp(copy,fb->index_pixels,bytes));
        for (int shape = HONDA_OVAL; shape <= HONDA_LOBED; ++shape) {
            memcpy(copy,fb->index_pixels,bytes);
            p.leaves = shape;
            CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
            CHECK(original == d->cache.branches && memcmp(copy,fb->index_pixels,bytes));
        }
        for (int mode = HONDA_SPRING; mode <= HONDA_GENERATIONS; ++mode) {
            fractus_palette before = fb->palette;
            p.palette = mode;
            CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
            CHECK(original == d->cache.branches && memcmp(&before,&fb->palette,sizeof before));
        }
        for (int season = 0; season < 4; ++season) {
            p.palette = colors[season];
            CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
            fractus_palette expected = fb->palette;
            fractus_honda_update_seasons(fb,p.leaves,season);
            CHECK(!memcmp(&expected,&fb->palette,sizeof expected));
        }
        /* Static winter keeps its leaves. Only the animated winter sheds them. */
        size_t full = leaf_pixels(fb);
        CHECK(full > 0);
        memcpy(copy,fb->index_pixels,bytes);
        p.palette = HONDA_SEASONS;
        p.season_phase = 2.45;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(leaf_pixels(fb) && memcmp(copy,fb->index_pixels,bytes));
        p.season_phase = 3.1;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(!leaf_pixels(fb));
        p.season_phase = 3.65;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(leaf_pixels(fb) > 0 && leaf_pixels(fb) < full);
        p.season_phase = 0;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(!memcmp(copy,fb->index_pixels,bytes) && original == d->cache.branches);
        p.palette = colors[i];
        if (p.palette == HONDA_SEASONS) p.season_phase = 3.625;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        memcpy(copy,fb->index_pixels,bytes);
        ++p.seed;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(!memcmp(copy,fb->index_pixels,bytes));
        p.variation = 30;
        if (i != HONDA_SYMMETRIC) { p.branching = 85; p.termination = 5; }
        p.growth = .9375;
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(memcmp(copy,fb->index_pixels,bytes));
        memcpy(copy,fb->index_pixels,bytes);
        fractus_honda_clear(&d->cache);
        CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,&p.window) == FRACTUS_STATUS_OK);
        CHECK(!memcmp(copy,fb->index_pixels,bytes));
        const char *path = "test_honda.json";
        fractus_graphic_metadata saved = {.kind=FRACTUS_GRAPHIC_KIND_HONDA,.width=640,.height=480,.params.honda=p}, loaded;
        CHECK(fractus_graphic_metadata_save_json(path,&saved) == FRACTUS_STATUS_OK);
        CHECK(fractus_graphic_metadata_load_json(path,&loaded) == FRACTUS_STATUS_OK);
        CHECK(loaded.params.honda.branching == p.branching && loaded.params.honda.termination == p.termination);
        CHECK(loaded.params.honda.season_phase == p.season_phase);
        CHECK(loaded.params.honda.leaves == p.leaves && loaded.params.honda.growth == p.growth);
        CHECK(loaded.params.honda.palette == p.palette && loaded.params.honda.projection == p.projection);
        CHECK(loaded.kind == saved.kind && loaded.params.honda.seed == p.seed &&
            loaded.params.honda.model == i && loaded.params.honda.variation == 30);
        CHECK(fractus_render_honda(fb,&loaded.params.honda,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
        CHECK(!memcmp(copy,fb->index_pixels,bytes));
        if (i == HONDA_SYMMETRIC) {
            /* Legacy files predate the style selectors, and sometimes growth too. */
            FILE *file = fopen(path,"r");
            CHECK(file);
            char json[4096];
            size_t n = fread(json,1,sizeof json-1,file);
            fclose(file);
            json[n] = 0;
            char *probabilities = strstr(json,"\"branching\"");
            CHECK(probabilities && strchr(probabilities,'\n'));
            memmove(probabilities,strchr(probabilities,'\n'),strlen(strchr(probabilities,'\n'))+1);
            char *plane = strstr(json,"\"projection\"");
            CHECK(plane && strchr(plane,'\n'));
            memmove(plane,strchr(plane,'\n'),strlen(strchr(plane,'\n'))+1);
            char *style = strstr(json,"\"color_mode\"");
            CHECK(style && strchr(style,'\n'));
            memmove(style,strchr(style,'\n'),strlen(strchr(style,'\n'))+1);
            file = fopen(path,"w");
            CHECK(file);
            fputs(json,file);
            fclose(file);
            CHECK(fractus_graphic_metadata_load_json(path,&loaded) == FRACTUS_STATUS_OK);
            CHECK(loaded.params.honda.palette == HONDA_SUMMER && loaded.params.honda.leaves == HONDA_LANCEOLATE);
            char *line = strstr(json,"\"leaves\"");
            CHECK(line && strchr(line,'\n'));
            file = fopen(path,"w");
            CHECK(file);
            *line = 0;
            fputs(json,file);
            fputs(strchr(line+1,'\n'),file);
            fclose(file);
            CHECK(fractus_graphic_metadata_load_json(path,&loaded) == FRACTUS_STATUS_OK);
            CHECK(loaded.params.honda.branching == 100 && loaded.params.honda.termination == 0);
            CHECK(!loaded.params.honda.leaves && loaded.params.honda.growth == 1);
        }
        remove(path);
    }
    fractus_honda_params sample = fractus_honda_preset(HONDA_SYMMETRIC);
    sample.ratio[0] = sample.ratio[1] = .5;
    CHECK(fabs(fractus_honda_dimension(&sample)-1) < 1e-10);
    CHECK(fractus_honda_segments(&sample) == 4095);
    sample.branching = 0;
    CHECK(fractus_honda_segments(&sample) == 12 && fractus_honda_dimension(&sample) == 0);
    sample.leaves = HONDA_OVAL;
    CHECK(fractus_render_honda(fb,&sample,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
    sample.termination = 100;
    CHECK(fractus_honda_segments(&sample) == 1);
    CHECK(fractus_render_honda(fb,&sample,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK && leaf_pixels(fb));
    CHECK(d->cache.levels == 1);
    sample.branching = 50;
    sample.termination = 0;
    CHECK(fabs(fractus_honda_dimension(&sample)-log(1.5)/log(2)) < 1e-10);
    sample.termination = 10;
    CHECK(fabs(fractus_honda_dimension(&sample)-log(1.35)/log(2)) < 1e-10);
    sample.variation = 50;
    CHECK(fractus_honda_dimension(&sample) < log(1.35)/log(2));
    CHECK(fractus_render_honda(fb,&sample,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
    memcpy(copy,fb->index_pixels,bytes);
    ++sample.seed;
    CHECK(fractus_render_honda(fb,&sample,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
    CHECK(memcmp(copy,fb->index_pixels,bytes));
    --sample.seed;
    CHECK(fractus_render_honda(fb,&sample,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
    CHECK(!memcmp(copy,fb->index_pixels,bytes));
    sample.branching = 101;
    CHECK(!fractus_honda_valid(&sample));
    sample.branching = 100;
    sample.termination = -1;
    CHECK(!fractus_honda_valid(&sample));
    free(copy);
    fractus_honda_params p = fractus_honda_preset(HONDA_SHRUB);
    p.level = 20;
    fractus_render_progress stop = {cancel_render,NULL};
    CHECK(fractus_render_honda(fb,&p,&d->cache,&stop,NULL) == FRACTUS_STATUS_CANCELLED);
    CHECK(!d->cache.branches);
    p.palette = HONDA_FRACTUS;
    fractus_palette palette = fb->palette;
    CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
    CHECK(!memcmp(&palette,&fb->palette,sizeof palette));
    original = d->cache.branches;
    p.window = (fractus_attractor_window){1,30,31,30,31};
    CHECK(fractus_render_honda(fb,&p,&d->cache,NULL,NULL) == FRACTUS_STATUS_OK);
    CHECK(original == d->cache.branches);
    for (size_t j = 0; j < bytes; ++j) CHECK(!fb->index_pixels[j]);
    p.growth = 1.1;
    CHECK(!fractus_honda_valid(&p));
    p.growth = 1;
    p.level = 21;
    CHECK(!fractus_honda_valid(&p));
    fractus_honda_clear(&d->cache);
    fractus_framebuffer_shutdown(&state.zone_overlay_framebuffer);
    fractus_font_library_shutdown(&state.fonts);
    fractus_ui_shutdown(&state.ui);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
