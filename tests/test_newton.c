#include <stdlib.h>
#include <math.h>
#include "app/dispatch.h"
#include "app/zoom.h"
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
    click(&state,100,120);
    CHECK(state.view == FRACTUS_APP_VIEW_NEWTON_MENU);
    click(&state,200,415);
    CHECK(state.view == FRACTUS_APP_VIEW_NEWTON_MENU);
    state.config.drawing_video_mode = FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2880X1800;
    click(&state,70,96);
    for (int i = 0; i < NEWTON_FIELDS; ++i) {
        CHECK(state.newton.fields[i].bounds.width == 73);
        if (i != NEWTON_DEGREE && i != NEWTON_PRECISION && i != NEWTON_LIMIT) CHECK(state.newton.fields[i].precision == 3);
    }
    CHECK(!strcmp(state.newton.fields[NEWTON_XMIN].text,"-2.400"));
    click(&state,380,205);
    CHECK(!strcmp(state.newton.fields[NEWTON_C_IMAG].text,"0.100"));
    click(&state,590,101);
    CHECK(!strcmp(state.newton.fields[NEWTON_XMIN].text,"-2.300"));
    state.config.drawing_video_mode = FRACTUS_DRAWING_VIDEO_MODE_WINDOW_640X480;
    CHECK(state.view == FRACTUS_APP_VIEW_NEWTON_CONFIG);
    click(&state,320,415);
    CHECK(state.view == FRACTUS_APP_VIEW_NEWTON_CONFIG);
    click(&state,380,101);
    CHECK(!strcmp(state.newton.fields[0].text,"4"));
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_NEWTON_MENU);
    for (int mode = NEWTON_BASINS; mode < NEWTON_MODES; ++mode) {
        click(&state,70,96);
        click(&state,440,232+24*mode);
        CHECK(state.view == FRACTUS_APP_VIEW_NEWTON_CONFIG && state.newton.mode == mode);
        if (mode == NEWTON_ESCAPE) {
            click(&state,380,257);
            CHECK(!strcmp(state.newton.fields[NEWTON_RADIUS].text,"10.100"));
        }
        if (mode >= NEWTON_ARGUMENT) strcpy(state.newton.fields[NEWTON_LIMIT].text,"12");
        strcpy(state.newton.fields[NEWTON_XMIN].text,"5");
        click(&state,200,415);
        CHECK(state.newton.error && state.view == FRACTUS_APP_VIEW_NEWTON_CONFIG);
        strcpy(state.newton.fields[NEWTON_XMIN].text,"-2");
        click(&state,200,415);
        CHECK(state.view == FRACTUS_APP_VIEW_NEWTON && state.newton.saved[0].degree == 3);
        fractus_ui_begin_frame(&state.ui);
        fractus_app_dispatch(&state);
        CHECK(state.running && state.present_is_drawing && state.zoom_history.count == 1);
        CHECK(fractus_app_zoom_history_push(&state.zoom_history,-1,1,-.75,.75,NULL));
        press_key(&state,'x');
        CHECK(state.attractor_visible.xmin == -2);
        press_key(&state,'z');
        CHECK(state.attractor_visible.xmin == -1 && state.attractor_visible.ymax == .75);
        press_key(&state,'m');
        CHECK(state.graphic_metadata_panel_visible);
        press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
        CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
        click(&state,100,120);
    }
    for (int model = 1; model < NEWTON_MODELS; ++model) {
        click(&state,70,96+24*model);
        CHECK(state.view == FRACTUS_APP_VIEW_NEWTON_CONFIG && state.newton.model == model);
        click(&state,70,96);
        CHECK(state.newton.model == model);
        if (model == NEWTON_POWER_SINE) {
            click(&state,380,101);
            CHECK(!strcmp(state.newton.fields[NEWTON_DEGREE].text,"4"));
        }
        click(&state,380,model == NEWTON_POWER_SINE ? 153 : 127);
        CHECK(!strcmp(state.newton.fields[NEWTON_IMAG].text,"0.100"));
        click(&state,200,415);
        CHECK(state.view == FRACTUS_APP_VIEW_NEWTON);
        fractus_ui_begin_frame(&state.ui);
        fractus_app_dispatch(&state);
        CHECK(state.running && state.present_is_drawing);
        press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
        click(&state,100,120);
        click(&state,70,96+24*model);
        CHECK(!strcmp(state.newton.fields[NEWTON_IMAG].text,"0.100"));
        click(&state,70,96+24*model);
        CHECK(state.view == FRACTUS_APP_VIEW_NEWTON_MENU);
    }
    press_key(&state,FRACTUS_PLATFORM_KEY_ESCAPE);
    CHECK(state.view == FRACTUS_APP_VIEW_MAIN_MENU);
    fractus_framebuffer fb = {0};
    CHECK(fractus_framebuffer_init(&fb,(fractus_size_u32){5,3}) == FRACTUS_STATUS_OK);
    fractus_newton_params p = {NEWTON_BASINS,3,80,6,{1,-1,1,-sqrt(.75),sqrt(.75)},NEWTON_POWER,1,0,10,1,0};
    fb.palette.entries[85] = (fractus_color_rgba8){17,42,99,255};
    fractus_palette original = fb.palette;
    uint8_t *mid = fb.index_pixels+fb.pitch_pixels;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[2] == 255 && mid[4] == 0 && mid[3] == 0);
    CHECK(fb.index_pixels[1] == 85 && fb.index_pixels[1+2*fb.pitch_pixels] == 170);
    CHECK(!memcmp(&original,&fb.palette,sizeof original));
    p.mode = NEWTON_SPEED;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[4] == 0 && mid[3] > 0 && mid[3] < 85);
    p.iterations = 1;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[3] == 255 && mid[4] == 0 && mid[1] > 0 && mid[1] < 85); /* -0.5 maps to 1 in exactly one step. */
    for (p.degree = 2; p.degree <= NEWTON_MAX_DEGREE; ++p.degree) {
        CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
        CHECK(mid[4] == 0 && mid[2] == 255);
        if (!(p.degree % 2)) CHECK(mid[0] == (p.degree/2)*(256/p.degree));
        CHECK(!memcmp(&original,&fb.palette,sizeof original));
    }
    CHECK(!fractus_newton_valid(&p));
    p.degree = 5;
    fractus_render_progress stop = {cancel_render,NULL};
    CHECK(fractus_render_newton(&fb,&p,&stop) == FRACTUS_STATUS_CANCELLED);
    fractus_graphic_metadata saved = {.kind=FRACTUS_GRAPHIC_KIND_NEWTON,.width=640,.height=480,.params.newton=p},loaded;
    CHECK(fractus_graphic_metadata_save_json("test_newton.json",&saved) == FRACTUS_STATUS_OK);
    CHECK(fractus_graphic_metadata_load_json("test_newton.json",&loaded) == FRACTUS_STATUS_OK);
    CHECK(loaded.kind == saved.kind && loaded.params.newton.mode == NEWTON_SPEED &&
        loaded.params.newton.degree == 5 && loaded.params.newton.iterations == 1 &&
        loaded.params.newton.precision == 6 && loaded.params.newton.window.ymin == p.window.ymin);
    FILE *legacy = fopen("test_newton.json","w");
    CHECK(legacy);
    fputs("{\"fractal_type\":\"newton\",\"resolution\":{\"width\":640,\"height\":480},"
        "\"parameters\":{\"polynomial\":\"z^n-1\",\"degree\":3,\"iterations\":80,\"tolerance_exponent\":6,"
        "\"color_mode\":0,\"xmin\":-2,\"xmax\":2,\"ymin\":-1,\"ymax\":1}}",legacy);
    fclose(legacy);
    CHECK(fractus_graphic_metadata_load_json("test_newton.json",&loaded) == FRACTUS_STATUS_OK);
    CHECK(loaded.params.newton.model == NEWTON_POWER && loaded.params.newton.c_real == 1 && loaded.params.newton.a_real == 1 && loaded.params.newton.a_imag == 0);
    CHECK(state.newton.saved[NEWTON_COSH].c_real == 0 && state.newton.saved[NEWTON_COSH].c_imag == 0);
    const char *legacy_functions[] = {"sin(z)", "sin(z)-1", "cosh(z)-1"};
    for (int i = 0; i < 3; ++i) {
        legacy = fopen("test_newton.json","w");
        CHECK(legacy);
        fprintf(legacy,"{\"fractal_type\":\"newton\",\"resolution\":{\"width\":640,\"height\":480},"
            "\"parameters\":{\"function\":\"%s\",\"degree\":0,\"iterations\":80,\"tolerance_exponent\":6,"
            "\"color_mode\":0,\"xmin\":-2,\"xmax\":2,\"ymin\":-1,\"ymax\":1}}",legacy_functions[i]);
        fclose(legacy);
        CHECK(fractus_graphic_metadata_load_json("test_newton.json",&loaded) == FRACTUS_STATUS_OK);
        CHECK(loaded.params.newton.model == (i == 2 ? NEWTON_COSH : NEWTON_SINE) &&
            loaded.params.newton.c_real == (i != 0));
    }
    for (int m = 1; m < NEWTON_MODELS; ++m) {
        saved.params.newton = state.newton.saved[m];
        CHECK(fractus_graphic_metadata_save_json("test_newton.json",&saved) == FRACTUS_STATUS_OK);
        CHECK(fractus_graphic_metadata_load_json("test_newton.json",&loaded) == FRACTUS_STATUS_OK);
        CHECK(loaded.params.newton.model == m && loaded.params.newton.a_imag == .1);
    }
    saved.params.newton = state.newton.saved[0];
    saved.params.newton.c_imag = -3;
    CHECK(fractus_graphic_metadata_save_json("test_newton.json",&saved) == FRACTUS_STATUS_OK);
    CHECK(fractus_graphic_metadata_load_json("test_newton.json",&loaded) == FRACTUS_STATUS_OK);
    CHECK(loaded.params.newton.mode == NEWTON_ESCAPE && loaded.params.newton.escape_radius == 10.1);
    CHECK(loaded.params.newton.c_real == 1 && loaded.params.newton.c_imag == -3);
    remove("test_newton.json");
    p = state.newton.saved[NEWTON_CUBIC];
    p.a_imag = 0;
    p.window = (fractus_attractor_window){1,-2,2,-1,1};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[2] == 255 && mid[3] == 255 && mid[0] == 85);
    p.mode = NEWTON_ITERATIONS;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[2] == 255 && mid[0] > 0 && mid[0] < 80);
    p.mode = NEWTON_MODULUS;
    p.iterations = 40;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 0 && mid[3] == 127);
    ++p.iterations;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 127 && mid[3] == 0);
    p.mode = NEWTON_ESCAPE;
    p.escape_radius = .5;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 47 && mid[3] == 0);
    p.escape_radius = 1;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 255);
    p.mode = NEWTON_ITERATIONS;
    p.a_real = 0;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[0] == 255);
    p.model = NEWTON_OCTIC;
    p.c_real = fractus_newton_default_constant(p.model);
    CHECK(!fractus_newton_valid(&p));
    p.degree = 8;
    p.mode = NEWTON_BASINS;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[1] == 128 && mid[3] == 0 && fb.index_pixels[2] == 64);
    /* With a = 0 only points already at a root can be accepted. */
    p.precision = 12;
    p.model = NEWTON_SEXTIC;
    p.c_real = fractus_newton_default_constant(p.model);
    p.degree = 6;
    double phi_root = cbrt((sqrt(5.)-1)/2);
    p.window = (fractus_attractor_window){1,phi_root,2,-1,1};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[0] == 0 && mid[1] == 255);
    p.model = NEWTON_COMPLEX;
    p.c_real = fractus_newton_default_constant(p.model);
    p.degree = 5;
    p.window = (fractus_attractor_window){1,-.8248532574408839,1,-1,1.1735287878155372};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && fb.index_pixels[0] == 51);
    for (int model = NEWTON_CUBIC; model <= NEWTON_COMPLEX; ++model) {
        fractus_newton_params q = state.newton.saved[model];
        q.a_real = q.a_imag = 0;
        q.window = (fractus_attractor_window){1,-1,1,-1,1};
        q.c_real = q.c_imag = 0;
        CHECK(fractus_render_newton(&fb,&q,NULL) == FRACTUS_STATUS_OK && mid[2] != 255);
        q.c_imag = 1;
        CHECK(fractus_render_newton(&fb,&q,NULL) == FRACTUS_STATUS_OK && mid[2] == 255);
    }
    const double pi = acos(-1.);
    p.degree = 0;
    p.a_real = 1;
    p.model = NEWTON_SINE;
    p.c_real = fractus_newton_default_constant(p.model);
    p.window = (fractus_attractor_window){1,-pi,pi,-1,1};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[0] == 176 && mid[2] == 0 && mid[4] == 80);
    CHECK(mid[1] == 255 && mid[3] == 255); /* cos(z) = 0 */
    p.window = (fractus_attractor_window){1,pi-1,pi+1,-.5,.5};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 80);

    p.c_real = 1;
    p.window = (fractus_attractor_window){1,pi/2,pi/2+2*pi,-1,1};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[0] == 0 && mid[2] == 255 && mid[4] == 80);
    p.model = NEWTON_SINH;
    p.c_real = 0;
    p.window = (fractus_attractor_window){1,-1,1,-pi,pi};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(fb.index_pixels[2] == 80 && mid[2] == 0 && mid[2+fb.pitch_pixels] == 176);
    p.c_imag = 1;
    p.window = (fractus_attractor_window){1,-1,1,pi/2-1,pi/2+1};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 0);
    char formula[72];
    const char *polynomials[] = {
        "z^3 - 2z = c = -2.000 + 0.000i", "z^6 + z^3 = c = 1.000 + 0.000i",
        "z^8 + 15z^4 = c = 16.000 + 0.000i",
        "z^5 - 3iz^3 - (5 + 2i)z^2 + 3z = c = -1.000 + 0.000i"
    };
    for (int model = NEWTON_CUBIC; model <= NEWTON_COMPLEX; ++model) {
        fractus_newton_format_equation(formula,sizeof formula,&state.newton.saved[model]);
        CHECK(!strcmp(formula,polynomials[model-NEWTON_CUBIC]));
    }
    fractus_newton_format_equation(formula,sizeof formula,&p);
    CHECK(!strcmp(formula,"sinh(z) = c = 0.000 + 1.000i"));
    p.c_imag = -1;
    fractus_newton_format_equation(formula,sizeof formula,&p);
    CHECK(!strcmp(formula,"sinh(z) = c = 0.000 - 1.000i"));
    p.c_real = 1;
    p.c_imag = 0;
    p.model = NEWTON_COSH;
    p.window = (fractus_attractor_window){1,-1,1,-2*pi,2*pi};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(fb.index_pixels[2] == 80 && mid[2] == 0 && mid[2+fb.pitch_pixels] == 176);
    p.mode = NEWTON_MODULUS;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 0);
    p.model = NEWTON_POWER_SINE;
    p.degree = 3;
    p.mode = NEWTON_BASINS;
    p.window = (fractus_attractor_window){1,-1,1,-1,1};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(mid[2] == 255 && mid[0] != 255 && mid[4] != 255 && mid[0] != mid[4]);
    p.model = NEWTON_POWER;
    p.degree = 2;
    p.c_real = -1;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
    CHECK(fb.index_pixels[2] == 0 && mid[2+fb.pitch_pixels] == 128);
    p.degree = 0;
    p.model = NEWTON_EXP;
    p.c_real = 0;
    p.c_imag = 1;
    p.window = (fractus_attractor_window){1,-1,1,pi/2-1,pi/2+1};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 0);
    p.c_imag = 0;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 255);
    p.model = NEWTON_TANGENT;
    p.c_real = 1;
    p.window = (fractus_attractor_window){1,0,pi/2,-1,1};
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 0 && mid[4] == 255);
    p.c_real = 0;
    p.c_imag = -1;
    CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK && mid[2] == 255);
    p.c_imag = 5.01;
    CHECK(!fractus_newton_valid(&p));
    p.c_imag = 0;
    p.a_real = 5.01;
    CHECK(!fractus_newton_valid(&p));
    fractus_framebuffer_shutdown(&fb);
    CHECK(fractus_framebuffer_init(&fb,(fractus_size_u32){96,72}) == FRACTUS_STATUS_OK);
    for (int model = NEWTON_SINE; model < NEWTON_MODELS; ++model) {
        p = state.newton.saved[model];
        p.a_imag = 0;
        for (int mode = 0; mode < NEWTON_MODES; ++mode) {
            p.mode = mode;
            CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
            if (mode == NEWTON_ESCAPE) continue;
            unsigned hits = 0;
            for (unsigned y = 0; y < fb.size.height; ++y)
                for (unsigned x = 0; x < fb.size.width; ++x)
                    hits += fb.index_pixels[y*fb.pitch_pixels+x] != 255;
            if (hits <= fb.size.width*fb.size.height/2) fprintf(stderr,"model=%d mode=%d hits=%u\n",model,mode,hits);
            CHECK(hits > fb.size.width*fb.size.height/2);
        }
    }
    const double examples[][3] = {{3,-.5,0},{2,1,1},{3,2,0}};
    for (int j = 0; j < 3; ++j) {
        p = (fractus_newton_params){NEWTON_ARGUMENT,(int)examples[j][0],40,6,{1,-2,2,-1.5,1.5},
            NEWTON_POWER,examples[j][1],examples[j][2],10,1,0};
        for (int mode = NEWTON_ARGUMENT; mode <= NEWTON_MODULUS; ++mode) {
            p.mode = mode;
            CHECK(fractus_render_newton(&fb,&p,NULL) == FRACTUS_STATUS_OK);
            int seen[256] = {0}, colors = 0;
            for (unsigned y = 0; y < fb.size.height; ++y)
                for (unsigned x = 0; x < fb.size.width; ++x)
                    seen[fb.index_pixels[y*fb.pitch_pixels+x]] = 1;
            for (int i = 0; i < 255; ++i) colors += seen[i];
            CHECK(colors > 30);
        }
    }
    fractus_framebuffer_shutdown(&fb);
    fractus_framebuffer_shutdown(&state.zone_overlay_framebuffer);
    fractus_font_library_shutdown(&state.fonts);
    fractus_app_buffers_shutdown(&state.core);
    return 0;
}
