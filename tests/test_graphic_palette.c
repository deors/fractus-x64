#include "app/dispatch.h"
#include "app/palette_editor.h"
#include "app/files.h"
#include "app/config.h"
#include "app/palette_flow.h"

#include <stdio.h>
#include <string.h>

static int check_palette(const char *path, uint8_t format)
{
    fractus_config config;
    fractus_framebuffer drawing = {0}, ui = {0};
    fractus_indexed_image image = {0};
    fractus_palette active, embedded;
    int passed = 0;

    if (fractus_config_init_default(&config) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_init(&drawing, (fractus_size_u32){16, 16}) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_init(&ui, (fractus_size_u32){16, 16}) != FRACTUS_STATUS_OK ||
        fractus_app_apply_config(&drawing, &config) != FRACTUS_STATUS_OK ||
        fractus_indexed_image_init(&image, (fractus_size_u32){640, 480}) != FRACTUS_STATUS_OK) {
        goto cleanup;
    }
    active = drawing.palette;
    embedded = active;
    embedded.entries[42].r ^= 0xffu;
    memset(image.pixels, 42, (size_t)image.pitch_pixels * image.size.height);
    if (fractus_indexed_graphic_save(path, &image, &embedded, format) != FRACTUS_STATUS_OK ||
        fractus_app_load_graphic_into_state_ex(path, &drawing, &config, NULL, NULL, NULL) != FRACTUS_STATUS_OK ||
        drawing.index_pixels[0] != 42 ||
        memcmp(&drawing.palette, &embedded, sizeof(embedded)) != 0) {
        goto cleanup;
    }
    fractus_app_restore_active_palette(&drawing, &ui, &config);
    passed = memcmp(&drawing.palette, &active, sizeof(active)) == 0;

cleanup:
    if (!passed) {
        fprintf(stderr, "Palette regression for %s\n", path);
    }
    remove(path);
    fractus_indexed_image_shutdown(&image);
    fractus_framebuffer_shutdown(&drawing);
    fractus_framebuffer_shutdown(&ui);
    return passed;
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

static int check_color_editor(void)
{
    static fractus_app_state state;
    fractus_size_u32 size = {640,480};
    fractus_framebuffer *fb = &state.core.ui_framebuffer;
    fractus_color_rgba8 color = {42,73,137,255};
    int passed = 0;
    if (fractus_app_buffers_init(&state.core,size) != FRACTUS_STATUS_OK ||
        fractus_ui_init(&state.ui,size) != FRACTUS_STATUS_OK ||
        fractus_font_library_load_archive(&state.fonts,FRACTUS_FONT_PATH) != FRACTUS_STATUS_OK ||
        fractus_config_init_default(&state.config) != FRACTUS_STATUS_OK) goto cleanup;
    state.running = 1;
    state.view = FRACTUS_APP_VIEW_PALETTE_EDIT_SELECT;
    for (unsigned i = FRACTUS_PALETTE_OFFSET; i < FRACTUS_PALETTE_SIZE; ++i)
        state.core.drawing_framebuffer.palette.entries[i] = color;
    click(&state,65,87);
    if (state.view != FRACTUS_APP_VIEW_PALETTE_EDIT_COLOR) goto cleanup;
    click(&state,330,204);
    if (state.palette_pending_color.r != 43 || !state.running) goto cleanup;
    if (fractus_framebuffer_sync_rgba(fb) != FRACTUS_STATUS_OK) goto cleanup;
    fractus_app_paint_palette_overlay(fb);
    /* Samples straddling the top, bottom and sides, including both upper corners. */
    const fractus_point_i32 visible[] = {{200,145},{200,333},{154,160},{485,160},{165,145},{480,145}};
    for (size_t i = 0; i < sizeof visible / sizeof visible[0]; ++i) {
        const uint8_t *pixel = fb->rgba_pixels + visible[i].y*fb->rgba_pitch_bytes + visible[i].x*4;
        if (memcmp(pixel,&color,4)) goto cleanup;
    }
    if (!memcmp(fb->rgba_pixels + 160*fb->rgba_pitch_bytes + 165*4,&color,4) ||
        memcmp(fb->rgba_pixels + 210*fb->rgba_pitch_bytes + 410*4,&state.palette_pending_color,4)) goto cleanup;
    passed = 1;
cleanup:
    if (!passed) fprintf(stderr,"Palette editor overlay regression\n");
    fractus_app_clear_palette_overlay();
    fractus_font_library_shutdown(&state.fonts);
    fractus_app_buffers_shutdown(&state.core);
    return passed;
}

int main(void)
{
    int ok = check_palette("test_graphic_palette.drsg", FRACTUS_GRAPHIC_OUTPUT_DRSG);
    ok &= check_palette("test_graphic_palette.png", FRACTUS_GRAPHIC_OUTPUT_PNG);
    ok &= check_palette("test_graphic_palette.bmp", FRACTUS_GRAPHIC_OUTPUT_BMP);
    ok &= check_color_editor();
    return ok ? 0 : 1;
}
