#include "io/formats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io/binary.h"

static const unsigned char fractus_palette_header_drsp[13] = {
    'd', 'e', 'o', 'r', 's', 0xb7, 'p', 'a', 'l', 'e', 't', 'a', 0x1a
};

fractus_status fractus_drsp_load(
    const char *path,
    fractus_palette *palette)
{
    FILE *file;
    uint8_t header[13];
    uint32_t i;

    if (path == NULL || palette == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    file = fopen(path, "rb");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fread(header, sizeof(header), 1u, file) != 1u ||
        memcmp(header, fractus_palette_header_drsp, sizeof(header)) != 0) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_palette_init_default(palette) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    for (i = FRACTUS_PALETTE_OFFSET; i < FRACTUS_PALETTE_SIZE; ++i) {
        uint8_t r;
        uint8_t g;
        uint8_t b;

        if (fractus_read_u8(file, &r) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &g) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &b) != FRACTUS_STATUS_OK) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }

        palette->entries[i].r = r;
        palette->entries[i].g = g;
        palette->entries[i].b = b;
        palette->entries[i].a = 255u;
    }

    fclose(file);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_drsp_save(
    const char *path,
    const fractus_palette *palette)
{
    FILE *file;
    uint32_t i;

    if (path == NULL || palette == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    file = fopen(path, "wb");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fwrite(fractus_palette_header_drsp, sizeof(fractus_palette_header_drsp), 1u, file) != 1u) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    for (i = FRACTUS_PALETTE_OFFSET; i < FRACTUS_PALETTE_SIZE; ++i) {
        if (fractus_write_u8(file, palette->entries[i].r) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, palette->entries[i].g) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, palette->entries[i].b) != FRACTUS_STATUS_OK) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
    }

    fclose(file);
    return FRACTUS_STATUS_OK;
}
