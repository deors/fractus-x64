#include "app/display.h"
#include "app/hud.h"
#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "app/fractal.h"

#include <stdio.h>
#include <string.h>
#include "app/render.h"

void fractus_app_note_render_time(
    const fractus_platform_context *platform,
    uint64_t started_ms,
    uint32_t *last_render_ms,
    int *has_render_time)
{
    uint64_t now_ms;
    uint64_t elapsed;

    if (platform == NULL || last_render_ms == NULL || has_render_time == NULL) {
        return;
    }

    now_ms = fractus_platform_get_ticks_ms(platform);
    elapsed = (now_ms >= started_ms) ? (now_ms - started_ms) : 0u;
    if (elapsed > 4294967295u) {
        elapsed = 4294967295u;
    }
    *last_render_ms = (uint32_t)elapsed;
    *has_render_time = 1;
}

static void fractus_app_present_drawing_now(
    fractus_platform_context *platform,
    const fractus_config *config,
    fractus_framebuffer *framebuffer)
{
    fractus_platform_surface surface;

    if (platform == NULL || config == NULL || framebuffer == NULL || !framebuffer->initialized) {
        fractus_framebuffer_end_chrome(framebuffer);
        return;
    }
    if (fractus_framebuffer_sync_rgba(framebuffer) != FRACTUS_STATUS_OK) {
        fractus_framebuffer_end_chrome(framebuffer);
        return;
    }

    surface.width = framebuffer->size.width;
    surface.height = framebuffer->size.height;
    surface.pitch_bytes = framebuffer->rgba_pitch_bytes;
    surface.pixel_format = FRACTUS_PLATFORM_PIXEL_FORMAT_RGBA8888;
    surface.present_mode = FRACTUS_PLATFORM_PRESENT_MODE_DRAWING;
    surface.pixels = framebuffer->rgba_pixels;
    if (fractus_app_configure_platform_for_present(platform, config, 1) != FRACTUS_STATUS_OK) {
        fractus_framebuffer_end_chrome(framebuffer);
        return;
    }
    (void)fractus_platform_present(platform, &surface);
    fractus_framebuffer_end_chrome(framebuffer);
}

static int fractus_app_report_render_progress(void *user, uint32_t rows_done, uint32_t rows_total)
{
    fractus_app_render_feedback *feedback = (fractus_app_render_feedback *)user;
    uint64_t now_ms;
    uint32_t percent;
    int escape_held = 0;

    if (feedback == NULL || feedback->platform == NULL || rows_total == 0u) {
        return 0;
    }

    fractus_platform_pump_events(feedback->platform);
    if (rows_done >= rows_total) {
        return 0;
    }

    now_ms = fractus_platform_get_ticks_ms(feedback->platform);
    if (now_ms >= feedback->started_ms &&
        now_ms - feedback->started_ms >= 400u &&
        !(feedback->painted && now_ms - feedback->last_present_ms < 200u) &&
        feedback->source != NULL &&
        feedback->scratch != NULL &&
        feedback->fonts != NULL &&
        fractus_app_copy_framebuffer_for_overlay(feedback->scratch, feedback->source) == FRACTUS_STATUS_OK) {
        if (feedback->blank_background) {
            size_t rgba_bytes = (size_t)feedback->scratch->rgba_pitch_bytes * (size_t)feedback->scratch->size.height;

            memset(feedback->scratch->rgba_pixels, 0, rgba_bytes);
            feedback->scratch->pixels_dirty = 0;
            feedback->scratch->palette_dirty = 0;
            feedback->scratch->chrome_overlay = 0;
        }
        percent = (uint32_t)(((uint64_t)rows_done * 100ull) / (uint64_t)rows_total);
        (void)fractus_app_draw_render_progress(feedback->scratch, feedback->fonts, percent);
        fractus_app_present_drawing_now(feedback->platform, feedback->config, feedback->scratch);
        feedback->last_present_ms = now_ms;
        feedback->painted = 1;
    }

    if (feedback->painted &&
        fractus_platform_consume_escape(feedback->platform, &escape_held)) {
        feedback->escape_held = escape_held;
        return 1;
    }
    return 0;
}

void fractus_app_begin_render_feedback(
    fractus_app_render_feedback *feedback,
    fractus_render_progress *progress,
    fractus_platform_context *platform,
    const fractus_config *config,
    fractus_framebuffer *source,
    fractus_framebuffer *scratch,
    const fractus_font_library *fonts,
    uint64_t started_ms)
{
    feedback->platform = platform;
    feedback->config = config;
    feedback->source = source;
    feedback->scratch = scratch;
    feedback->fonts = fonts;
    feedback->started_ms = started_ms;
    feedback->last_present_ms = started_ms;
    feedback->painted = 0;
    feedback->escape_held = 0;
    feedback->blank_background = 0;
    progress->report = fractus_app_report_render_progress;
    progress->user = feedback;
}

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
    const char *failure_log)
{
    if (status == FRACTUS_STATUS_CANCELLED) {
        *view = config_view;
        *save_next_graphic = 0;
        *render_save_next_graphic = 0;
        *save_requested_this_frame = 0;
        *present_is_drawing = 0;
        *present_framebuffer = ui_framebuffer;
        *render_aborted = 1;
        if (feedback != NULL && feedback->escape_held) {
            *swallow_escape = 1;
        }
        return 1;
    }
    if (status != FRACTUS_STATUS_OK) {
        fractus_app_log(failure_log);
        return 0;
    }
    *needs_render = 0;
    fractus_app_note_render_time(platform, render_started_ms, last_render_ms, has_render_time);
    return 1;
}
