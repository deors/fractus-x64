#ifndef FRACTUS_APP_RENDER_H
#define FRACTUS_APP_RENDER_H

#include "app/app.h"

typedef struct fractus_app_render_feedback {
    fractus_platform_context *platform;
    const fractus_config *config;
    fractus_framebuffer *source;
    fractus_framebuffer *scratch;
    const fractus_font_library *fonts;
    uint64_t started_ms;
    uint64_t last_present_ms;
    int painted;
    int escape_held;
    int blank_background;
} fractus_app_render_feedback;

void fractus_app_note_render_time(
    const fractus_platform_context *platform,
    uint64_t started_ms,
    uint32_t *last_render_ms,
    int *has_render_time);

void fractus_app_begin_render_feedback(
    fractus_app_render_feedback *feedback,
    fractus_render_progress *progress,
    fractus_platform_context *platform,
    const fractus_config *config,
    fractus_framebuffer *source,
    fractus_framebuffer *scratch,
    const fractus_font_library *fonts,
    uint64_t started_ms);

int fractus_app_finish_render(
    fractus_status status,
    const fractus_app_render_feedback *feedback,
    fractus_app_view config_view,
    int *needs_render,
    fractus_app_view *view,
    int *save_next_graphic,
    int *render_save_next_graphic,
    int *save_requested_this_frame,
    int *present_is_drawing,
    fractus_framebuffer **present_framebuffer,
    fractus_framebuffer *ui_framebuffer,
    int *render_aborted,
    int *swallow_escape,
    fractus_platform_context *platform,
    uint64_t render_started_ms,
    uint32_t *last_render_ms,
    int *has_render_time,
    const char *failure_log);

#endif
