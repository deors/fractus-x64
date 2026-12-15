#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "app/fractal.h"

#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "app/display.h"

fractus_status fractus_app_apply_palette(
    fractus_framebuffer *framebuffer,
    const fractus_palette *palette)
{
    if (framebuffer == NULL || palette == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    framebuffer->palette = *palette;
    framebuffer->palette_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_resolve_drawing_video_mode(
    const fractus_config *config,
    fractus_size_u32 *size,
    int *fullscreen)
{
    if (config == NULL || size == NULL || fullscreen == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    *fullscreen = 0;
    switch (config->drawing_video_mode) {
    case FRACTUS_DRAWING_VIDEO_MODE_WINDOW_800X600:
        *size = (fractus_size_u32){800u, 600u};
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_WINDOW_1024X768:
        *size = (fractus_size_u32){1024u, 768u};
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_WINDOW_1280X960:
        *size = (fractus_size_u32){1280u, 960u};
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1280X720:
        *size = (fractus_size_u32){1280u, 720u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1920X1080:
        *size = (fractus_size_u32){1920u, 1080u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2560X1440:
        *size = (fractus_size_u32){2560u, 1440u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_3840X2160:
        *size = (fractus_size_u32){3840u, 2160u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1440X900:
        *size = (fractus_size_u32){1440u, 900u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1920X1200:
        *size = (fractus_size_u32){1920u, 1200u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2880X1800:
        *size = (fractus_size_u32){2880u, 1800u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_WINDOW_640X480:
    default:
        *size = (fractus_size_u32){640u, 480u};
        break;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_resize_drawing_framebuffer(
    fractus_framebuffer *framebuffer,
    const fractus_framebuffer *palette_source,
    fractus_size_u32 size)
{
    fractus_palette palette;

    if (framebuffer == NULL || palette_source == NULL ||
        !framebuffer->initialized || !palette_source->initialized ||
        size.width == 0u || size.height == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (framebuffer->size.width == size.width && framebuffer->size.height == size.height) {
        return FRACTUS_STATUS_OK;
    }

    palette = palette_source->palette;
    fractus_framebuffer_shutdown(framebuffer);
    if (fractus_framebuffer_init(framebuffer, size) != FRACTUS_STATUS_OK ||
        fractus_app_apply_palette(framebuffer, &palette) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_ensure_drawing_framebuffer_size(
    const fractus_config *config,
    fractus_framebuffer *framebuffer,
    const fractus_framebuffer *palette_source)
{
    fractus_size_u32 size;
    int fullscreen;

    if (config == NULL || framebuffer == NULL || palette_source == NULL ||
        !framebuffer->initialized || !palette_source->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_app_resolve_drawing_video_mode(config, &size, &fullscreen) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_app_resize_drawing_framebuffer(framebuffer, palette_source, size);
}

fractus_status fractus_app_configure_platform_for_present(
    fractus_platform_context *platform,
    const fractus_config *config,
    int drawing)
{
    fractus_size_u32 size;
    int fullscreen;

    if (platform == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (drawing) {
        if (fractus_app_resolve_drawing_video_mode(config, &size, &fullscreen) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        return fractus_platform_set_video_mode(
            platform,
            size,
            fullscreen,
            FRACTUS_PLATFORM_WINDOW_FIT_CONTENT);
    }

    size = platform->config.logical_size;
    return fractus_platform_set_video_mode(
        platform,
        size,
        0,
        FRACTUS_PLATFORM_WINDOW_FIT_INTEGER);
}

fractus_status fractus_app_copy_framebuffer_for_overlay(
    fractus_framebuffer *target,
    const fractus_framebuffer *source)
{
    size_t pixel_count;

    if (target == NULL || source == NULL || !source->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (!target->initialized ||
        target->size.width != source->size.width ||
        target->size.height != source->size.height) {
        if (target->initialized) {
            fractus_framebuffer_shutdown(target);
        }
        if (fractus_framebuffer_init(target, source->size) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    pixel_count = (size_t)source->size.width * (size_t)source->size.height;
    memcpy(target->index_pixels, source->index_pixels, pixel_count);
    target->palette = source->palette;
    target->pixels_dirty = 1;
    target->palette_dirty = 1;
    target->chrome_overlay = 0;
    return FRACTUS_STATUS_OK;
}

uint32_t fractus_app_drawing_text_scale(uint32_t height)
{
    if (height >= 2000u) {
        return 4u;
    }
    if (height >= 1200u) {
        return 3u;
    }
    if (height >= 720u) {
        return 2u;
    }
    return 1u;
}
