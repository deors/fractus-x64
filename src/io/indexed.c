#include "io/formats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io/indexed.h"
#include "io/bmp.h"
#include "io/png.h"

uint8_t fractus_graphic_output_format_normalize(uint8_t format)
{
    if (format == (uint8_t)FRACTUS_GRAPHIC_OUTPUT_PNG ||
        format == (uint8_t)FRACTUS_GRAPHIC_OUTPUT_BMP) {
        return format;
    }

    return (uint8_t)FRACTUS_GRAPHIC_OUTPUT_DRSG;
}

const char *fractus_graphic_output_extension(uint8_t format)
{
    format = fractus_graphic_output_format_normalize(format);
    if (format == (uint8_t)FRACTUS_GRAPHIC_OUTPUT_PNG) {
        return ".png";
    }
    if (format == (uint8_t)FRACTUS_GRAPHIC_OUTPUT_BMP) {
        return ".bmp";
    }

    return ".drsg";
}

int fractus_indexed_dimensions_fit(uint32_t width, uint32_t height)
{
    if (width == 0u || height == 0u || width > 33554431u) {
        return 0;
    }

    return height <= (33554432u / (width + 1u));
}

fractus_status fractus_indexed_graphic_load(
    const char *path,
    fractus_indexed_image *image,
    fractus_palette *palette,
    uint16_t *video_mode)
{
    if (fractus_formats_has_extension(path, ".png")) {
        return fractus_png_load(path, image, palette, video_mode);
    }
    if (fractus_formats_has_extension(path, ".bmp")) {
        return fractus_bmp_load(path, image, palette, video_mode);
    }
    return fractus_drsg_load(path, image, palette, video_mode);
}

fractus_status fractus_indexed_graphic_save(
    const char *path,
    const fractus_indexed_image *image,
    const fractus_palette *palette,
    uint8_t format)
{
    format = fractus_graphic_output_format_normalize(format);
    if (format == (uint8_t)FRACTUS_GRAPHIC_OUTPUT_PNG) {
        return fractus_png_save(path, image, palette);
    }
    if (format == (uint8_t)FRACTUS_GRAPHIC_OUTPUT_BMP) {
        return fractus_bmp_save(path, image, palette);
    }
    return fractus_drsg_save(path, image, palette);
}
