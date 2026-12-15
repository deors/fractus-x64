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

int main(void)
{
    int ok = check_palette("test_graphic_palette.drsg", FRACTUS_GRAPHIC_OUTPUT_DRSG);
    ok &= check_palette("test_graphic_palette.png", FRACTUS_GRAPHIC_OUTPUT_PNG);
    ok &= check_palette("test_graphic_palette.bmp", FRACTUS_GRAPHIC_OUTPUT_BMP);
    return ok ? 0 : 1;
}
