#ifndef FRACTUS_IO_BINARY_H
#define FRACTUS_IO_BINARY_H

#include "base/types.h"
#include <stdio.h>

fractus_status fractus_read_u8(FILE *file, uint8_t *value);

fractus_status fractus_write_u8(FILE *file, uint8_t value);

fractus_status fractus_read_i16_le(FILE *file, int16_t *value);

fractus_status fractus_write_i16_le(FILE *file, int16_t value);

fractus_status fractus_read_u16_le(FILE *file, uint16_t *value);

fractus_status fractus_write_u16_le(FILE *file, uint16_t value);

fractus_status fractus_read_u32_le(FILE *file, uint32_t *value);

fractus_status fractus_write_u32_le(FILE *file, uint32_t value);

#endif
