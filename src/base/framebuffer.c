#include "base/framebuffer.h"

#include <stdlib.h>
#include <string.h>

fractus_status fractus_framebuffer_init(
    fractus_framebuffer *framebuffer,
    fractus_size_u32 size)
{
    size_t index_count;
    size_t rgba_count;

    if (framebuffer == NULL || size.width == 0u || size.height == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    index_count = (size_t)size.width * (size_t)size.height;
    rgba_count = index_count * 4u;

    framebuffer->size = size;
    framebuffer->pitch_pixels = size.width;
    framebuffer->rgba_pitch_bytes = size.width * 4u;
    framebuffer->index_pixels = (uint8_t *)calloc(index_count, sizeof(uint8_t));
    framebuffer->rgba_pixels = (uint8_t *)calloc(rgba_count, sizeof(uint8_t));

    if (framebuffer->index_pixels == NULL || framebuffer->rgba_pixels == NULL) {
        fractus_framebuffer_shutdown(framebuffer);
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_palette_init_default(&framebuffer->palette) != FRACTUS_STATUS_OK) {
        fractus_framebuffer_shutdown(framebuffer);
        return FRACTUS_STATUS_ERROR;
    }

    framebuffer->pixels_dirty = 1;
    framebuffer->palette_dirty = 1;
    framebuffer->chrome_overlay = 0;
    framebuffer->initialized = 1;
    return FRACTUS_STATUS_OK;
}

void fractus_framebuffer_shutdown(fractus_framebuffer *framebuffer)
{
    if (framebuffer == NULL) {
        return;
    }

    free(framebuffer->index_pixels);
    free(framebuffer->rgba_pixels);

    framebuffer->index_pixels = NULL;
    framebuffer->rgba_pixels = NULL;
    framebuffer->size.width = 0u;
    framebuffer->size.height = 0u;
    framebuffer->pitch_pixels = 0u;
    framebuffer->rgba_pitch_bytes = 0u;
    framebuffer->pixels_dirty = 0;
    framebuffer->palette_dirty = 0;
    framebuffer->chrome_overlay = 0;
    framebuffer->initialized = 0;
}

fractus_status fractus_framebuffer_clear(
    fractus_framebuffer *framebuffer,
    uint8_t color_index)
{
    size_t count;

    if (framebuffer == NULL || !framebuffer->initialized || framebuffer->index_pixels == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    count = (size_t)framebuffer->size.width * (size_t)framebuffer->size.height;
    memset(framebuffer->index_pixels, color_index, count);
    framebuffer->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_framebuffer_set_pixel(
    fractus_framebuffer *framebuffer,
    uint32_t x,
    uint32_t y,
    uint8_t color_index)
{
    size_t offset;

    if (framebuffer == NULL || !framebuffer->initialized ||
        x >= framebuffer->size.width || y >= framebuffer->size.height) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    offset = (size_t)y * (size_t)framebuffer->pitch_pixels + (size_t)x;
    framebuffer->index_pixels[offset] = color_index;
    framebuffer->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_framebuffer_get_pixel(
    const fractus_framebuffer *framebuffer,
    uint32_t x,
    uint32_t y,
    uint8_t *color_index)
{
    size_t offset;

    if (framebuffer == NULL || !framebuffer->initialized || color_index == NULL ||
        x >= framebuffer->size.width || y >= framebuffer->size.height) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    offset = (size_t)y * (size_t)framebuffer->pitch_pixels + (size_t)x;
    *color_index = framebuffer->index_pixels[offset];
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_framebuffer_sync_rgba(fractus_framebuffer *framebuffer)
{
    size_t total_pixels;
    size_t i;
    const uint8_t *src;
    uint8_t *dst;

    if (framebuffer == NULL || !framebuffer->initialized ||
        framebuffer->index_pixels == NULL || framebuffer->rgba_pixels == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (!framebuffer->pixels_dirty && !framebuffer->palette_dirty) {
        return FRACTUS_STATUS_OK;
    }

    total_pixels = (size_t)framebuffer->size.width * (size_t)framebuffer->size.height;
    src = framebuffer->index_pixels;
    dst = framebuffer->rgba_pixels;

    for (i = 0u; i < total_pixels; ++i) {
        const uint8_t index = src[i];
        const fractus_color_rgba8 color = framebuffer->palette.entries[index];
        const size_t out_index = i * 4u;

        dst[out_index + 0u] = color.r;
        dst[out_index + 1u] = color.g;
        dst[out_index + 2u] = color.b;
        dst[out_index + 3u] = color.a;
    }

    framebuffer->pixels_dirty = 0;
    framebuffer->palette_dirty = 0;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_framebuffer_cycle_palette(
    fractus_framebuffer *framebuffer,
    uint32_t offset,
    uint32_t span,
    int direction)
{
    fractus_status status;

    if (framebuffer == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    status = fractus_palette_cycle(&framebuffer->palette, offset, span, direction);
    if (status != FRACTUS_STATUS_OK) {
        return status;
    }

    framebuffer->palette_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_framebuffer_begin_chrome(fractus_framebuffer *framebuffer)
{
    if (framebuffer == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (framebuffer->chrome_overlay) {
        return FRACTUS_STATUS_OK;
    }

    if (fractus_framebuffer_sync_rgba(framebuffer) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    framebuffer->chrome_overlay = 1;
    return FRACTUS_STATUS_OK;
}

void fractus_framebuffer_end_chrome(fractus_framebuffer *framebuffer)
{
    if (framebuffer != NULL) {
        framebuffer->chrome_overlay = 0;
    }
}

fractus_status fractus_framebuffer_write_rgba(
    fractus_framebuffer *framebuffer,
    int32_t x,
    int32_t y,
    fractus_color_rgba8 color)
{
    size_t offset;

    if (framebuffer == NULL || !framebuffer->initialized || framebuffer->rgba_pixels == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (x < 0 || y < 0 ||
        x >= (int32_t)framebuffer->size.width ||
        y >= (int32_t)framebuffer->size.height) {
        return FRACTUS_STATUS_OK;
    }

    offset = (size_t)y * (size_t)framebuffer->rgba_pitch_bytes + (size_t)x * 4u;
    framebuffer->rgba_pixels[offset + 0u] = color.r;
    framebuffer->rgba_pixels[offset + 1u] = color.g;
    framebuffer->rgba_pixels[offset + 2u] = color.b;
    framebuffer->rgba_pixels[offset + 3u] = color.a;
    return FRACTUS_STATUS_OK;
}
