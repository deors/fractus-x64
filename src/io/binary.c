#include "io/formats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io/binary.h"

fractus_status fractus_read_u8(FILE *file, uint8_t *value)
{
    if (file == NULL || value == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    return (fread(value, sizeof(*value), 1u, file) == 1u) ? FRACTUS_STATUS_OK : FRACTUS_STATUS_ERROR;
}

fractus_status fractus_write_u8(FILE *file, uint8_t value)
{
    if (file == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    return (fwrite(&value, sizeof(value), 1u, file) == 1u) ? FRACTUS_STATUS_OK : FRACTUS_STATUS_ERROR;
}

fractus_status fractus_read_i16_le(FILE *file, int16_t *value)
{
    uint8_t bytes[2];

    if (file == NULL || value == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fread(bytes, sizeof(bytes), 1u, file) != 1u) {
        return FRACTUS_STATUS_ERROR;
    }

    *value = (int16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_write_i16_le(FILE *file, int16_t value)
{
    uint8_t bytes[2];

    if (file == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    bytes[0] = (uint8_t)((uint16_t)value & 0xffu);
    bytes[1] = (uint8_t)(((uint16_t)value >> 8u) & 0xffu);

    return (fwrite(bytes, sizeof(bytes), 1u, file) == 1u) ? FRACTUS_STATUS_OK : FRACTUS_STATUS_ERROR;
}

fractus_status fractus_read_u16_le(FILE *file, uint16_t *value)
{
    uint8_t bytes[2];

    if (file == NULL || value == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fread(bytes, sizeof(bytes), 1u, file) != 1u) {
        return FRACTUS_STATUS_ERROR;
    }

    *value = (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_write_u16_le(FILE *file, uint16_t value)
{
    uint8_t bytes[2];

    if (file == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    bytes[0] = (uint8_t)(value & 0xffu);
    bytes[1] = (uint8_t)((value >> 8u) & 0xffu);

    return (fwrite(bytes, sizeof(bytes), 1u, file) == 1u) ? FRACTUS_STATUS_OK : FRACTUS_STATUS_ERROR;
}

fractus_status fractus_read_u32_le(FILE *file, uint32_t *value)
{
    uint8_t bytes[4];

    if (file == NULL || value == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fread(bytes, sizeof(bytes), 1u, file) != 1u) {
        return FRACTUS_STATUS_ERROR;
    }

    *value = (uint32_t)bytes[0] |
             ((uint32_t)bytes[1] << 8u) |
             ((uint32_t)bytes[2] << 16u) |
             ((uint32_t)bytes[3] << 24u);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_write_u32_le(FILE *file, uint32_t value)
{
    uint8_t bytes[4];

    if (file == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    bytes[0] = (uint8_t)(value & 0xffu);
    bytes[1] = (uint8_t)((value >> 8u) & 0xffu);
    bytes[2] = (uint8_t)((value >> 16u) & 0xffu);
    bytes[3] = (uint8_t)((value >> 24u) & 0xffu);

    return (fwrite(bytes, sizeof(bytes), 1u, file) == 1u) ? FRACTUS_STATUS_OK : FRACTUS_STATUS_ERROR;
}
