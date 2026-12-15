#include "io/formats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io/indexed.h"
#include "io/binary.h"
#include "io/bmp.h"

fractus_status fractus_bmp_save(
    const char *path,
    const fractus_indexed_image *image,
    const fractus_palette *palette)
{
    FILE *file;
    uint32_t width;
    uint32_t height;
    uint32_t row_stride;
    uint32_t image_size;
    uint32_t file_header_size = 14u;
    uint32_t info_header_size = 40u;
    uint32_t palette_size_bytes = 256u * 4u;
    uint32_t data_offset = file_header_size + info_header_size + palette_size_bytes;
    uint32_t file_size;
    uint32_t i;
    int32_t y;
    static const uint8_t padding[4] = {0u, 0u, 0u, 0u};
    size_t pad_len;

    if (path == NULL || image == NULL || palette == NULL || !image->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    width = image->size.width;
    height = image->size.height;
    if (width == 0u || height == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    row_stride = (width + 3u) & ~3u;
    pad_len = (size_t)(row_stride - width);
    image_size = row_stride * height;
    file_size = data_offset + image_size;

    file = fopen(path, "wb");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    /* BITMAPFILEHEADER (14 bytes) */
    if (fractus_write_u8(file, 'B') != FRACTUS_STATUS_OK ||
        fractus_write_u8(file, 'M') != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, file_size) != FRACTUS_STATUS_OK ||
        fractus_write_u16_le(file, 0u) != FRACTUS_STATUS_OK ||
        fractus_write_u16_le(file, 0u) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, data_offset) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    /* BITMAPINFOHEADER (40 bytes) */
    if (fractus_write_u32_le(file, info_header_size) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, width) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, height) != FRACTUS_STATUS_OK ||
        fractus_write_u16_le(file, 1u) != FRACTUS_STATUS_OK ||
        fractus_write_u16_le(file, 8u) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, 0u) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, image_size) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, 2835u) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, 2835u) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, 256u) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, 0u) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    /* RGBQUAD palette table (256 * 4 = 1024 bytes: Blue, Green, Red, Reserved) */
    for (i = 0u; i < FRACTUS_PALETTE_SIZE; ++i) {
        if (fractus_write_u8(file, palette->entries[i].b) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, palette->entries[i].g) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, palette->entries[i].r) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, 0u) != FRACTUS_STATUS_OK) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
    }

    /* Bitmap data (bottom-to-top raster scanlines) */
    for (y = (int32_t)height - 1; y >= 0; --y) {
        const uint8_t *row = image->pixels + ((size_t)y * image->pitch_pixels);
        if (fwrite(row, (size_t)width, 1u, file) != 1u) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
        if (pad_len > 0u) {
            if (fwrite(padding, pad_len, 1u, file) != 1u) {
                fclose(file);
                return FRACTUS_STATUS_ERROR;
            }
        }
    }

    fclose(file);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_bmp_load(
    const char *path,
    fractus_indexed_image *image,
    fractus_palette *palette,
    uint16_t *video_mode)
{
    FILE *file;
    fractus_indexed_image loaded;
    fractus_palette loaded_palette;
    fractus_size_u32 size;
    uint32_t file_size;
    uint32_t data_offset;
    uint32_t header_size;
    uint32_t compression;
    uint32_t colors_used;
    uint32_t width;
    uint32_t height;
    uint32_t row_stride;
    uint32_t y;
    uint16_t planes;
    uint16_t bit_count;
    int32_t width_s;
    int32_t height_s;
    int top_down = 0;
    long palette_pos;
    uint8_t magic[2];

    if (path == NULL || image == NULL || palette == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    memset(&loaded, 0, sizeof(loaded));
    file = fopen(path, "rb");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fread(magic, 2u, 1u, file) != 1u || magic[0] != (uint8_t)'B' || magic[1] != (uint8_t)'M' ||
        fractus_read_u32_le(file, &file_size) != FRACTUS_STATUS_OK ||
        fractus_read_u16_le(file, &planes) != FRACTUS_STATUS_OK ||
        fractus_read_u16_le(file, &bit_count) != FRACTUS_STATUS_OK ||
        fractus_read_u32_le(file, &data_offset) != FRACTUS_STATUS_OK ||
        fractus_read_u32_le(file, &header_size) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    if (header_size != 40u) {
        fclose(file);
        return FRACTUS_STATUS_UNSUPPORTED;
    }

    if (fractus_read_u32_le(file, &file_size) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }
    width_s = (int32_t)file_size;
    if (fractus_read_u32_le(file, &file_size) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }
    height_s = (int32_t)file_size;
    if (fractus_read_u16_le(file, &planes) != FRACTUS_STATUS_OK ||
        fractus_read_u16_le(file, &bit_count) != FRACTUS_STATUS_OK ||
        fractus_read_u32_le(file, &compression) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    if (width_s <= 0 || height_s == 0 || planes != 1u || bit_count != 8u || compression != 0u) {
        fclose(file);
        return FRACTUS_STATUS_UNSUPPORTED;
    }

    width = (uint32_t)width_s;
    if (height_s < 0) {
        height = (uint32_t)(-(height_s + 1)) + 1u;
        top_down = 1;
    } else {
        height = (uint32_t)height_s;
    }
    if (!fractus_indexed_dimensions_fit(width, height)) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_read_u32_le(file, &file_size) != FRACTUS_STATUS_OK ||
        fractus_read_u32_le(file, &file_size) != FRACTUS_STATUS_OK ||
        fractus_read_u32_le(file, &file_size) != FRACTUS_STATUS_OK ||
        fractus_read_u32_le(file, &colors_used) != FRACTUS_STATUS_OK ||
        fractus_read_u32_le(file, &file_size) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    if (colors_used == 0u) {
        colors_used = 256u;
    }
    if (colors_used > 256u) {
        fclose(file);
        return FRACTUS_STATUS_UNSUPPORTED;
    }

    if (fractus_palette_init_default(&loaded_palette) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    for (y = 0u; y < colors_used; ++y) {
        uint8_t b;
        uint8_t g;
        uint8_t r;
        uint8_t reserved;

        if (fractus_read_u8(file, &b) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &g) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &r) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &reserved) != FRACTUS_STATUS_OK) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
        (void)reserved;
        loaded_palette.entries[y].r = r;
        loaded_palette.entries[y].g = g;
        loaded_palette.entries[y].b = b;
        loaded_palette.entries[y].a = 255u;
    }

    palette_pos = ftell(file);
    if (palette_pos < 0 || (uint32_t)palette_pos > data_offset ||
        fseek(file, (long)data_offset, SEEK_SET) != 0) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    size.width = width;
    size.height = height;
    if (fractus_indexed_image_init(&loaded, size) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    row_stride = (width + 3u) & ~3u;
    for (y = 0u; y < height; ++y) {
        uint32_t dest_y = top_down ? y : (height - 1u - y);
        uint8_t *row = loaded.pixels + ((size_t)dest_y * loaded.pitch_pixels);
        uint8_t padding[3];
        size_t pad_len = (size_t)(row_stride - width);

        if (fread(row, width, 1u, file) != 1u ||
            (pad_len > 0u && fread(padding, pad_len, 1u, file) != 1u)) {
            fractus_indexed_image_shutdown(&loaded);
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
    }

    fclose(file);
    if (video_mode != NULL) {
        *video_mode = 0u;
    }
    *palette = loaded_palette;
    *image = loaded;
    return FRACTUS_STATUS_OK;
}
