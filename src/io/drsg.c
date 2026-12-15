#include "io/formats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io/binary.h"

static const unsigned char fractus_graphic_header_drsg[14] = {
    'd', 'e', 'o', 'r', 's', 0xb7, 'g', 'r', 'a', 'f', 'i', 'c', 'o', 0x1a
};

/* Header word [3] of a .drsg. Ids 0..11 are fixed so older files still load.
   New sizes are appended. This numbering is not drawing_video_mode. */
#define FRACTUS_DRSG_VIDEO_MODE_LAST 14u

static fractus_status fractus_drsg_video_mode_info(
    uint16_t video_mode,
    fractus_size_u32 *size,
    uint16_t *chunk_count)
{
    fractus_size_u32 resolved_size;
    uint16_t resolved_chunk_count;

    switch (video_mode) {
    case 0u:
        resolved_size.width = 320u;
        resolved_size.height = 200u;
        resolved_chunk_count = 2u;
        break;
    case 1u:
        resolved_size.width = 640u;
        resolved_size.height = 400u;
        resolved_chunk_count = 8u;
        break;
    case 2u:
        resolved_size.width = 640u;
        resolved_size.height = 480u;
        resolved_chunk_count = 10u;
        break;
    case 3u:
        resolved_size.width = 800u;
        resolved_size.height = 600u;
        resolved_chunk_count = 16u;
        break;
    case 4u:
        resolved_size.width = 1024u;
        resolved_size.height = 768u;
        resolved_chunk_count = 32u;
        break;
    case 5u:
        resolved_size.width = 640u;
        resolved_size.height = 350u;
        resolved_chunk_count = 8u;
        break;
    case 6u:
        resolved_size.width = 1280u;
        resolved_size.height = 1024u;
        resolved_chunk_count = 64u;
        break;
    case 7u:
        resolved_size.width = 1280u;
        resolved_size.height = 960u;
        resolved_chunk_count = 1u;
        break;
    case 8u:
        resolved_size.width = 1280u;
        resolved_size.height = 720u;
        resolved_chunk_count = 1u;
        break;
    case 9u:
        resolved_size.width = 1920u;
        resolved_size.height = 1080u;
        resolved_chunk_count = 1u;
        break;
    case 10u:
        resolved_size.width = 2560u;
        resolved_size.height = 1440u;
        resolved_chunk_count = 1u;
        break;
    case 11u:
        resolved_size.width = 3840u;
        resolved_size.height = 2160u;
        resolved_chunk_count = 1u;
        break;
    case 12u:
        resolved_size.width = 1440u;
        resolved_size.height = 900u;
        resolved_chunk_count = 1u;
        break;
    case 13u:
        resolved_size.width = 1920u;
        resolved_size.height = 1200u;
        resolved_chunk_count = 1u;
        break;
    case 14u:
        resolved_size.width = 2880u;
        resolved_size.height = 1800u;
        resolved_chunk_count = 1u;
        break;
    default:
        return FRACTUS_STATUS_UNSUPPORTED;
    }

    if (size != NULL) {
        *size = resolved_size;
    }

    if (chunk_count != NULL) {
        *chunk_count = resolved_chunk_count;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_drsg_load(
    const char *path,
    fractus_indexed_image *image,
    fractus_palette *palette,
    uint16_t *video_mode)
{
    FILE *file;
    uint8_t file_prefix[14];
    uint16_t header[FRACTUS_DRSG_HEADER_WORD_COUNT];
    fractus_size_u32 expected_size;
    fractus_indexed_image loaded_image;
    uint16_t expected_chunk_count;
    uint32_t chunk;
    uint32_t rows_per_chunk;
    fractus_status status;

    if (path == NULL || image == NULL || palette == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    memset(&loaded_image, 0, sizeof(loaded_image));
    file = fopen(path, "rb");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fread(file_prefix, sizeof(file_prefix), 1u, file) != 1u ||
        memcmp(file_prefix, fractus_graphic_header_drsg, sizeof(fractus_graphic_header_drsg)) != 0) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    for (chunk = 0u; chunk < FRACTUS_DRSG_HEADER_WORD_COUNT; ++chunk) {
        if (fractus_read_u16_le(file, &header[chunk]) != FRACTUS_STATUS_OK) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (header[0] != 1u) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    status = fractus_drsg_video_mode_info(header[3], &expected_size, &expected_chunk_count);
    if (status != FRACTUS_STATUS_OK) {
        fclose(file);
        return status;
    }

    if (header[1] != expected_size.width ||
        header[2] != expected_size.height ||
        header[4] != expected_chunk_count ||
        expected_chunk_count == 0u ||
        (expected_size.height % expected_chunk_count) != 0u) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_palette_init_default(palette) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    for (chunk = 0u; chunk < FRACTUS_PALETTE_SIZE; ++chunk) {
        uint8_t r;
        uint8_t g;
        uint8_t b;

        if (fractus_read_u8(file, &r) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &g) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &b) != FRACTUS_STATUS_OK) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }

        palette->entries[chunk].r = r;
        palette->entries[chunk].g = g;
        palette->entries[chunk].b = b;
        palette->entries[chunk].a = 255u;
    }

    if (fractus_indexed_image_init(&loaded_image, expected_size) != FRACTUS_STATUS_OK) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    rows_per_chunk = expected_size.height / expected_chunk_count;
    for (chunk = 0u; chunk < expected_chunk_count; ++chunk) {
        size_t chunk_size = (size_t)expected_size.width * rows_per_chunk;
        uint8_t *chunk_pixels = loaded_image.pixels + ((size_t)chunk * rows_per_chunk * loaded_image.pitch_pixels);

        if (fread(chunk_pixels, chunk_size, 1u, file) != 1u) {
            fractus_indexed_image_shutdown(&loaded_image);
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (video_mode != NULL) {
        *video_mode = header[3];
    }

    *image = loaded_image;
    fclose(file);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_drsg_save(
    const char *path,
    const fractus_indexed_image *image,
    const fractus_palette *palette)
{
    FILE *file;
    uint16_t header[FRACTUS_DRSG_HEADER_WORD_COUNT];
    uint16_t video_mode;
    uint16_t chunk_count;
    uint32_t i;
    uint32_t rows_per_chunk;
    fractus_status status;

    if (path == NULL || image == NULL || palette == NULL || !image->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    status = FRACTUS_STATUS_UNSUPPORTED;
    chunk_count = 0u;
    for (video_mode = 0u; video_mode <= FRACTUS_DRSG_VIDEO_MODE_LAST; ++video_mode) {
        fractus_size_u32 known_size;
        uint16_t known_chunk_count;

        if (fractus_drsg_video_mode_info(video_mode, &known_size, &known_chunk_count) != FRACTUS_STATUS_OK) {
            continue;
        }

        if (known_size.width == image->size.width && known_size.height == image->size.height) {
            chunk_count = known_chunk_count;
            status = FRACTUS_STATUS_OK;
            break;
        }
    }

    if (status != FRACTUS_STATUS_OK || chunk_count == 0u || (image->size.height % chunk_count) != 0u) {
        return FRACTUS_STATUS_UNSUPPORTED;
    }

    memset(header, 0, sizeof(header));
    header[0] = 1u;
    header[1] = (uint16_t)image->size.width;
    header[2] = (uint16_t)image->size.height;
    header[3] = video_mode;
    header[4] = chunk_count;

    file = fopen(path, "wb");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fwrite(fractus_graphic_header_drsg, sizeof(fractus_graphic_header_drsg), 1u, file) != 1u) {
        fclose(file);
        return FRACTUS_STATUS_ERROR;
    }

    for (i = 0u; i < FRACTUS_DRSG_HEADER_WORD_COUNT; ++i) {
        if (fractus_write_u16_le(file, header[i]) != FRACTUS_STATUS_OK) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
    }

    for (i = 0u; i < FRACTUS_PALETTE_SIZE; ++i) {
        if (fractus_write_u8(file, palette->entries[i].r) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, palette->entries[i].g) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, palette->entries[i].b) != FRACTUS_STATUS_OK) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
    }

    rows_per_chunk = image->size.height / chunk_count;
    for (i = 0u; i < chunk_count; ++i) {
        size_t chunk_size = (size_t)image->size.width * rows_per_chunk;
        const uint8_t *chunk_pixels = image->pixels + ((size_t)i * rows_per_chunk * image->pitch_pixels);

        if (fwrite(chunk_pixels, chunk_size, 1u, file) != 1u) {
            fclose(file);
            return FRACTUS_STATUS_ERROR;
        }
    }

    fclose(file);
    return FRACTUS_STATUS_OK;
}
