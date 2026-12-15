#ifndef FRACTUS_APP_DISPLAY_H
#define FRACTUS_APP_DISPLAY_H

#include "app/app.h"

uint32_t fractus_app_drawing_text_scale(uint32_t height);

fractus_status fractus_app_apply_palette(
    fractus_framebuffer *framebuffer,
    const fractus_palette *palette);

fractus_status fractus_app_resolve_drawing_video_mode(
    const fractus_config *config,
    fractus_size_u32 *size,
    int *fullscreen);

fractus_status fractus_app_resize_drawing_framebuffer(
    fractus_framebuffer *framebuffer,
    const fractus_framebuffer *palette_source,
    fractus_size_u32 size);

fractus_status fractus_app_ensure_drawing_framebuffer_size(
    const fractus_config *config,
    fractus_framebuffer *framebuffer,
    const fractus_framebuffer *palette_source);

fractus_status fractus_app_configure_platform_for_present(
    fractus_platform_context *platform,
    const fractus_config *config,
    int drawing);

fractus_status fractus_app_copy_framebuffer_for_overlay(
    fractus_framebuffer *target,
    const fractus_framebuffer *source);

#endif
