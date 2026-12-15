#ifndef FRACTUS_IO_PNG_H
#define FRACTUS_IO_PNG_H

#include "io/formats.h"
#include <stdio.h>

fractus_status fractus_png_save(
    const char *path,
    const fractus_indexed_image *image,
    const fractus_palette *palette);

fractus_status fractus_png_load(
    const char *path,
    fractus_indexed_image *image,
    fractus_palette *palette,
    uint16_t *video_mode);

#endif
