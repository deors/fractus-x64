#include "base/framebuffer.h"

#include <stdlib.h>
#include <string.h>

static const fractus_color_rgba8 fractus_system_colors[FRACTUS_SYSTEM_COLOR_COUNT] = {
    {0u, 0u, 0u, 255u},
    {161u, 0u, 0u, 255u},
    {242u, 40u, 40u, 255u},
    {0u, 129u, 64u, 255u},
    {40u, 242u, 40u, 255u},
    {0u, 64u, 129u, 255u},
    {40u, 40u, 242u, 255u},
    {129u, 129u, 129u, 255u},
    {194u, 194u, 194u, 255u},
    {161u, 161u, 64u, 255u},
    {242u, 242u, 40u, 255u},
    {161u, 182u, 242u, 255u},
    {101u, 222u, 242u, 255u},
    {161u, 60u, 60u, 255u},
    {202u, 121u, 60u, 255u},
    {242u, 242u, 242u, 255u}
};

fractus_color_rgba8 fractus_system_color(uint8_t index)
{
    if (index >= FRACTUS_SYSTEM_COLOR_COUNT) {
        return fractus_system_colors[0];
    }

    return fractus_system_colors[index];
}

fractus_status fractus_palette_install_system(fractus_palette *palette)
{
    uint32_t i;

    if (palette == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0u; i < FRACTUS_SYSTEM_COLOR_COUNT; ++i) {
        palette->entries[i] = fractus_system_colors[i];
    }

    for (; i < FRACTUS_PALETTE_SIZE; ++i) {
        palette->entries[i] = fractus_system_colors[0];
    }

    return FRACTUS_STATUS_OK;
}

static fractus_color_rgba8 fractus_rgba8(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    fractus_color_rgba8 color;

    color.r = r;
    color.g = g;
    color.b = b;
    color.a = a;
    return color;
}

fractus_status fractus_palette_init_default(fractus_palette *palette)
{
    uint32_t i;

    if (palette == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = FRACTUS_PALETTE_OFFSET; i < FRACTUS_PALETTE_SIZE; ++i) {
        const uint8_t t = (uint8_t)(i - FRACTUS_PALETTE_OFFSET);

        palette->entries[i] = fractus_rgba8(
            t,
            (uint8_t)((t * 5u) & 0xffu),
            (uint8_t)(255u - t),
            255);
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_palette_set_entry(
    fractus_palette *palette,
    uint32_t index,
    fractus_color_rgba8 color)
{
    if (palette == NULL || index >= FRACTUS_PALETTE_SIZE) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    palette->entries[index] = color;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_palette_get_entry(
    const fractus_palette *palette,
    uint32_t index,
    fractus_color_rgba8 *color)
{
    if (palette == NULL || color == NULL || index >= FRACTUS_PALETTE_SIZE) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    *color = palette->entries[index];
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_palette_cycle(
    fractus_palette *palette,
    uint32_t offset,
    uint32_t span,
    int direction)
{
    fractus_color_rgba8 temp[FRACTUS_PALETTE_SIZE];
    uint32_t i;

    if (palette == NULL || span < 2u || offset >= FRACTUS_PALETTE_SIZE || (offset + span) > FRACTUS_PALETTE_SIZE) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (direction >= 0) {
        const fractus_color_rgba8 last = palette->entries[offset + span - 1u];
        for (i = 0u; i < span - 1u; ++i) {
            temp[offset + i + 1u] = palette->entries[offset + i];
        }
        temp[offset] = last;
    } else {
        const fractus_color_rgba8 first = palette->entries[offset];
        for (i = 0u; i < span - 1u; ++i) {
            temp[offset + i] = palette->entries[offset + i + 1u];
        }
        temp[offset + span - 1u] = first;
    }

    for (i = 0u; i < span; ++i) {
        palette->entries[offset + i] = temp[offset + i];
    }

    return FRACTUS_STATUS_OK;
}
