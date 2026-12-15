#include "app/display.h"
#include "app/dispatch.h"
#include <stdio.h>
#include <string.h>
#include "app/navigation.h"
#include "app/dialogs.h"
#include "app/palette_flow.h"
#include "app/render.h"
#include "app/hud.h"
#include "app/zoom.h"

void fractus_app_draw_rectangular(fractus_app_state *state, fractus_drawing_frame *frame)
{
    fractus_size_u32 previous_drawing_size = state->core.drawing_framebuffer.size;
    state->zone_selection.active = 0;
    state->zone_selection.has_first_corner = 0;
    state->present_framebuffer = &state->core.drawing_framebuffer;
    state->present_is_drawing = 1;
    if (fractus_app_ensure_drawing_framebuffer_size(&state->config, &state->core.drawing_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: drawing framebuffer resize failed");
        state->running = 0;
    } else {
        if (previous_drawing_size.width != state->core.drawing_framebuffer.size.width ||
            previous_drawing_size.height != state->core.drawing_framebuffer.size.height) {
            state->plasma_rectangular_needs_render = 1;
        }
    }
    if (state->running) {
        if (state->plasma_rectangular_needs_render) {
            state->render_started_ms = fractus_platform_get_ticks_ms(&state->platform);
            if (fractus_app_render_plasma_rectangular(
                    &state->platform,
                    &state->core.drawing_framebuffer,
                    &state->fonts,
                    &state->plasma_rectangular_params,
                    &frame->render_save_next_graphic,
                    state->runtime_error_message,
                    sizeof(state->runtime_error_message),
                    state->last_saved_filename,
                    sizeof(state->last_saved_filename),
                    state->config.graphic_output_format) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: plasma rectangular render failed");
                state->running = 0;
            } else {
                state->plasma_rectangular_needs_render = 0;
                fractus_app_note_render_time(&state->platform, state->render_started_ms, &state->last_render_ms, &state->has_render_time);
            }
        } else if (frame->render_save_next_graphic) {
            fractus_graphic_metadata metadata = fractus_graphic_metadata_from_plasma_rectangular(
                &state->plasma_rectangular_params,
                state->core.drawing_framebuffer.size.width,
                state->core.drawing_framebuffer.size.height);
            if (fractus_app_save_next_graphic_if_requested_ex(
                    &state->platform,
                    &state->core.drawing_framebuffer,
                    &metadata,
                    &frame->render_save_next_graphic,
                    state->runtime_error_message,
                    sizeof(state->runtime_error_message),
                    state->last_saved_filename,
                    sizeof(state->last_saved_filename),
                    state->config.graphic_output_format) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: plasma rectangular save failed");
                state->running = 0;
            }
        }
    }
    if (state->running && (state->drawing_footer_visible || state->graphic_metadata_panel_visible)) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: plasma rectangular overlay copy failed");
            state->running = 0;
        } else {
            if (state->drawing_footer_visible) {
                (void)fractus_app_draw_drawing_footer_ex(
                    &state->zone_overlay_framebuffer,
                    &state->fonts,
                    "ESC o botón derecho: menú - G: grabar - M: metadatos\nF/Del: flujo paleta - +/-: velocidad flujo - I: información",
                    state->last_saved_filename,
                    0);
            }
            if (state->graphic_metadata_panel_visible) {
                fractus_graphic_metadata metadata = fractus_graphic_metadata_from_plasma_rectangular(
                    &state->plasma_rectangular_params,
                    state->core.drawing_framebuffer.size.width,
                    state->core.drawing_framebuffer.size.height);
                (void)fractus_app_draw_graphic_metadata_panel(&state->zone_overlay_framebuffer, &state->fonts, &metadata, state->drawing_footer_visible);
            }
            state->present_framebuffer = &state->zone_overlay_framebuffer;
            state->present_is_drawing = 1;
        }
    }
}

void fractus_app_draw_fractint(fractus_app_state *state, fractus_drawing_frame *frame)
{
    fractus_size_u32 previous_drawing_size = state->core.drawing_framebuffer.size;
    state->zone_selection.active = 0;
    state->zone_selection.has_first_corner = 0;
    state->present_framebuffer = &state->core.drawing_framebuffer;
    state->present_is_drawing = 1;
    if (fractus_app_ensure_drawing_framebuffer_size(&state->config, &state->core.drawing_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: drawing framebuffer resize failed");
        state->running = 0;
    } else {
        if (previous_drawing_size.width != state->core.drawing_framebuffer.size.width ||
            previous_drawing_size.height != state->core.drawing_framebuffer.size.height) {
            state->plasma_fractint_needs_render = 1;
        }
    }
    if (state->running) {
        if (state->plasma_fractint_needs_render) {
            state->render_started_ms = fractus_platform_get_ticks_ms(&state->platform);
            if (fractus_app_render_plasma_fractint(
                    &state->platform,
                    &state->core.drawing_framebuffer,
                    &state->fonts,
                    &state->plasma_fractint_params,
                    &frame->render_save_next_graphic,
                    state->runtime_error_message,
                    sizeof(state->runtime_error_message),
                    state->last_saved_filename,
                    sizeof(state->last_saved_filename),
                    state->config.graphic_output_format) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: plasma fractint render failed");
                state->running = 0;
            } else {
                state->plasma_fractint_needs_render = 0;
                fractus_app_note_render_time(&state->platform, state->render_started_ms, &state->last_render_ms, &state->has_render_time);
            }
        } else if (frame->render_save_next_graphic) {
            fractus_graphic_metadata metadata = fractus_graphic_metadata_from_plasma_fractint(
                &state->plasma_fractint_params,
                state->core.drawing_framebuffer.size.width,
                state->core.drawing_framebuffer.size.height);
            if (fractus_app_save_next_graphic_if_requested_ex(
                    &state->platform,
                    &state->core.drawing_framebuffer,
                    &metadata,
                    &frame->render_save_next_graphic,
                    state->runtime_error_message,
                    sizeof(state->runtime_error_message),
                    state->last_saved_filename,
                    sizeof(state->last_saved_filename),
                    state->config.graphic_output_format) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: plasma fractint save failed");
                state->running = 0;
            }
        }
    }
    if (state->running && (state->drawing_footer_visible || state->graphic_metadata_panel_visible)) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: plasma fractint overlay copy failed");
            state->running = 0;
        } else {
            if (state->drawing_footer_visible) {
                (void)fractus_app_draw_drawing_footer_ex(
                    &state->zone_overlay_framebuffer,
                    &state->fonts,
                    "ESC o botón derecho: menú - G: grabar - M: metadatos\nF/Del: flujo paleta - +/-: velocidad flujo - I: información",
                    state->last_saved_filename,
                    0);
            }
            if (state->graphic_metadata_panel_visible) {
                fractus_graphic_metadata metadata = fractus_graphic_metadata_from_plasma_fractint(
                    &state->plasma_fractint_params,
                    state->core.drawing_framebuffer.size.width,
                    state->core.drawing_framebuffer.size.height);
                (void)fractus_app_draw_graphic_metadata_panel(&state->zone_overlay_framebuffer, &state->fonts, &metadata, state->drawing_footer_visible);
            }
            state->present_framebuffer = &state->zone_overlay_framebuffer;
            state->present_is_drawing = 1;
        }
    }
}

void fractus_app_draw_circular(fractus_app_state *state, fractus_drawing_frame *frame)
{
    fractus_size_u32 previous_drawing_size = state->core.drawing_framebuffer.size;
    state->zone_selection.active = 0;
    state->zone_selection.has_first_corner = 0;
    state->present_framebuffer = &state->core.drawing_framebuffer;
    state->present_is_drawing = 1;
    if (fractus_app_ensure_drawing_framebuffer_size(&state->config, &state->core.drawing_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: drawing framebuffer resize failed");
        state->running = 0;
    } else {
        if (previous_drawing_size.width != state->core.drawing_framebuffer.size.width ||
            previous_drawing_size.height != state->core.drawing_framebuffer.size.height) {
            state->plasma_circular_needs_render = 1;
        }
    }
    if (state->running) {
        if (state->plasma_circular_needs_render) {
            fractus_app_render_feedback render_feedback;
            fractus_render_progress render_progress;

            state->render_started_ms = fractus_platform_get_ticks_ms(&state->platform);
            fractus_app_begin_render_feedback(
                &render_feedback,
                &render_progress,
                &state->platform,
                &state->config,
                &state->core.drawing_framebuffer,
                &state->zone_overlay_framebuffer,
                &state->fonts,
                state->render_started_ms);
            render_feedback.blank_background = 1;
            if (!fractus_app_finish_render(
                    fractus_app_render_plasma_circular(
                        &state->platform,
                        &state->core.drawing_framebuffer,
                        &state->fonts,
                        &state->plasma_circular_params,
                        &frame->render_save_next_graphic,
                        state->runtime_error_message,
                        sizeof(state->runtime_error_message),
                        state->last_saved_filename,
                        sizeof(state->last_saved_filename),
                        &render_progress,
                        state->config.graphic_output_format),
                    &render_feedback,
                    FRACTUS_APP_VIEW_PLASMA_CIRCULAR_CONFIG,
                    &state->plasma_circular_needs_render,
                    &state->view,
                    &state->save_next_graphic,
                    &frame->render_save_next_graphic,
                    &frame->save_requested_this_frame,
                    &state->present_is_drawing,
                    &state->present_framebuffer,
                    &state->core.ui_framebuffer,
                    &frame->render_aborted,
                    &state->swallow_escape,
                    &state->platform,
                    state->render_started_ms,
                    &state->last_render_ms,
                    &state->has_render_time,
                    "runtime: circular plasma render failed")) {
                state->running = 0;
            }
            if (frame->render_aborted) {
                state->plasma_circular_pending = state->plasma_circular_params;
                fractus_app_init_plasma_fields(
                    &state->plasma_fields,
                    state->plasma_rectangular_params.seed,
                    state->plasma_rectangular_params.dispersion,
                    state->plasma_fractint_params.seed,
                    state->plasma_fractint_params.dispersion,
                    state->plasma_circular_pending.seed,
                    state->plasma_circular_pending.circle_count,
                    state->plasma_circular_pending.max_radius);
            }
        } else if (frame->render_save_next_graphic) {
            fractus_graphic_metadata metadata = fractus_graphic_metadata_from_plasma_circular(
                &state->plasma_circular_params,
                state->core.drawing_framebuffer.size.width,
                state->core.drawing_framebuffer.size.height);
            if (fractus_app_save_next_graphic_if_requested_ex(
                    &state->platform,
                    &state->core.drawing_framebuffer,
                    &metadata,
                    &frame->render_save_next_graphic,
                    state->runtime_error_message,
                    sizeof(state->runtime_error_message),
                    state->last_saved_filename,
                    sizeof(state->last_saved_filename),
                    state->config.graphic_output_format) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: circular plasma save failed");
                state->running = 0;
            }
        }
    }
    if (state->running && !frame->render_aborted && (state->drawing_footer_visible || state->graphic_metadata_panel_visible)) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: plasma circular overlay copy failed");
            state->running = 0;
        } else {
            if (state->drawing_footer_visible) {
                (void)fractus_app_draw_drawing_footer_ex(
                    &state->zone_overlay_framebuffer,
                    &state->fonts,
                    "ESC o botón derecho: menú - G: grabar - M: metadatos\nF/Del: flujo paleta - +/-: velocidad flujo - I: información",
                    state->last_saved_filename,
                    0);
            }
            if (state->graphic_metadata_panel_visible) {
                fractus_graphic_metadata metadata = fractus_graphic_metadata_from_plasma_circular(
                    &state->plasma_circular_params,
                    state->core.drawing_framebuffer.size.width,
                    state->core.drawing_framebuffer.size.height);
                (void)fractus_app_draw_graphic_metadata_panel(&state->zone_overlay_framebuffer, &state->fonts, &metadata, state->drawing_footer_visible);
            }
            state->present_framebuffer = &state->zone_overlay_framebuffer;
            state->present_is_drawing = 1;
        }
    }
}
