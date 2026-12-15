#ifndef FRACTUS_IO_BMP_H
#define FRACTUS_IO_BMP_H

#include "io/formats.h"
#include <stdio.h>

fractus_status fractus_bmp_load(
    const char *path,
    fractus_indexed_image *image,
    fractus_palette *palette,
    uint16_t *video_mode);

#endif
