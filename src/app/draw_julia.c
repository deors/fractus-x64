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
#include "app/julia_playback.h"

void fractus_app_draw_julia(fractus_app_state *state, fractus_drawing_frame *frame)
{
    fractus_size_u32 previous_drawing_size = state->core.drawing_framebuffer.size;
    state->present_framebuffer = &state->core.drawing_framebuffer;
    state->present_is_drawing = 1;
    if (fractus_app_ensure_drawing_framebuffer_size(&state->config, &state->core.drawing_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: drawing framebuffer resize failed");
        state->running = 0;
    } else {
        if (previous_drawing_size.width != state->core.drawing_framebuffer.size.width ||
            previous_drawing_size.height != state->core.drawing_framebuffer.size.height) {
            state->julia_needs_render = 1;
        }
        if (fractus_app_handle_zone_selection_input(
                &state->platform,
                &state->core.drawing_framebuffer,
                &state->ui,
                &state->julia_params.xmin,
                &state->julia_params.xmax,
                &state->julia_params.ymin,
                &state->julia_params.ymax,
                &state->julia_params.precise,
                &state->zone_selection,
                &state->zoom_history)) {
            state->drawing_presented_once = 0;
            state->save_next_graphic = 0;
            frame->render_save_next_graphic = 0;
            frame->save_requested_this_frame = 0;
            state->drawing_footer_visible = 0;
            state->graphic_metadata_panel_visible = 0;
            state->julia_needs_render = 1;
        }
    }
    if (state->running) {
        if (state->julia_needs_render && fractus_app_restore_julia_frame(state)) {
            state->julia_needs_render = 0;
            state->has_render_time = 0;
        }
        if (state->julia_needs_render) {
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
            if (!fractus_app_finish_render(
                    fractus_app_render_julia(
                        &state->platform,
                        &state->core.drawing_framebuffer,
                        &state->fonts,
                        &state->julia_params,
                        &frame->render_save_next_graphic,
                        state->runtime_error_message,
                        sizeof(state->runtime_error_message),
                        state->last_saved_filename,
                        sizeof(state->last_saved_filename),
                        &render_progress,
                        state->config.graphic_output_format),
                    &render_feedback,
                    FRACTUS_APP_VIEW_JULIA_CONFIG,
                    &state->julia_needs_render,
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
                    "runtime: julia render failed")) {
                state->running = 0;
            }
            if (state->running && !frame->render_aborted) fractus_app_cache_julia_frame(state);
            if (frame->render_aborted) {
                if (state->playback.active) {
                    state->julia_params.constant_real = state->julia_pending.constant_real;
                    state->julia_params.constant_imag = state->julia_pending.constant_imag;
                }
                state->julia_pending = state->julia_params;
                fractus_app_init_julia_fields(
                    &state->julia_fields,
                    state->julia_pending.xmin,
                    state->julia_pending.xmax,
                    state->julia_pending.ymin,
                    state->julia_pending.ymax,
                    state->julia_pending.constant_real,
                    state->julia_pending.constant_imag,
                    state->julia_pending.max_iterations,
                    state->julia_pending.escape_radius_squared);
            }
        } else if (frame->render_save_next_graphic) {
            fractus_graphic_metadata metadata = fractus_graphic_metadata_from_julia(
                &state->julia_params,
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
                fractus_app_log("runtime: julia save failed");
                state->running = 0;
            }
        }
    }
    if (state->running && !frame->render_aborted && (state->drawing_footer_visible || state->zone_selection.active || state->graphic_metadata_panel_visible)) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: julia selection overlay failed");
            state->running = 0;
        } else {
            if (state->drawing_footer_visible) {
                (void)fractus_app_draw_drawing_footer_ex(
                    &state->zone_overlay_framebuffer,
                    &state->fonts,
                    state->playback.active ?
                    "ESC: salir - Espacio: pausa/reanudar - G: grabar fotograma\nF: flujo de paleta - M: metadatos - I: información" :
                    "ESC: menú - G: grabar - S: sel. zona - derecho: desplazar - rueda: zoom\nZ/X: avanzar/retroceder nivel zoom - M: metadatos - F/Del: flujo paleta - +/-: velocidad flujo - I: información",
                    state->last_saved_filename,
                    1);
            }
            if (state->zone_selection.active) {
                (void)fractus_app_draw_zone_selection_overlay(&state->platform, &state->zone_overlay_framebuffer, &state->ui, &state->zone_selection);
            }
            if (state->graphic_metadata_panel_visible) {
                fractus_graphic_metadata metadata = fractus_graphic_metadata_from_julia(
                    &state->julia_params,
                    state->core.drawing_framebuffer.size.width,
                    state->core.drawing_framebuffer.size.height);
                (void)fractus_app_draw_graphic_metadata_panel(&state->zone_overlay_framebuffer, &state->fonts, &metadata, state->drawing_footer_visible);
            }
            state->present_framebuffer = &state->zone_overlay_framebuffer;
            state->present_is_drawing = 1;
        }
    }
}

void fractus_app_draw_julia_dem(fractus_app_state *state, fractus_drawing_frame *frame)
{
    fractus_size_u32 previous_drawing_size = state->core.drawing_framebuffer.size;
    state->present_framebuffer = &state->core.drawing_framebuffer;
    state->present_is_drawing = 1;
    if (fractus_app_ensure_drawing_framebuffer_size(&state->config, &state->core.drawing_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: drawing framebuffer resize failed");
        state->running = 0;
    } else {
        if (previous_drawing_size.width != state->core.drawing_framebuffer.size.width ||
            previous_drawing_size.height != state->core.drawing_framebuffer.size.height) {
            state->julia_dem_needs_render = 1;
        }
        if (fractus_app_handle_zone_selection_input(
                &state->platform,
                &state->core.drawing_framebuffer,
                &state->ui,
                &state->julia_dem_params.xmin,
                &state->julia_dem_params.xmax,
                &state->julia_dem_params.ymin,
                &state->julia_dem_params.ymax,
                &state->julia_dem_params.precise,
                &state->zone_selection,
                &state->zoom_history)) {
            state->drawing_presented_once = 0;
            state->save_next_graphic = 0;
            frame->render_save_next_graphic = 0;
            frame->save_requested_this_frame = 0;
            state->drawing_footer_visible = 0;
            state->graphic_metadata_panel_visible = 0;
            state->julia_dem_needs_render = 1;
        }
    }
    if (state->running) {
        if (state->julia_dem_needs_render && fractus_app_restore_julia_frame(state)) {
            state->julia_dem_needs_render = 0;
            state->has_render_time = 0;
        }
        if (state->julia_dem_needs_render) {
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
            if (!fractus_app_finish_render(
                    fractus_app_render_julia_dem(
                        &state->platform,
                        &state->core.drawing_framebuffer,
                        &state->fonts,
                        &state->julia_dem_params,
                        &frame->render_save_next_graphic,
                        state->runtime_error_message,
                        sizeof(state->runtime_error_message),
                        state->last_saved_filename,
                        sizeof(state->last_saved_filename),
                        &render_progress,
                        state->config.graphic_output_format),
                    &render_feedback,
                    FRACTUS_APP_VIEW_JULIA_DEM_CONFIG,
                    &state->julia_dem_needs_render,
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
                    "runtime: julia dem render failed")) {
                state->running = 0;
            }
            if (state->running && !frame->render_aborted) fractus_app_cache_julia_frame(state);
            if (frame->render_aborted) {
                if (state->playback.active) {
                    state->julia_dem_params.constant_real = state->julia_dem_pending.constant_real;
                    state->julia_dem_params.constant_imag = state->julia_dem_pending.constant_imag;
                }
                state->julia_dem_pending = state->julia_dem_params;
                fractus_app_init_julia_fields(
                    &state->julia_dem_fields,
                    state->julia_dem_pending.xmin,
                    state->julia_dem_pending.xmax,
                    state->julia_dem_pending.ymin,
                    state->julia_dem_pending.ymax,
                    state->julia_dem_pending.constant_real,
                    state->julia_dem_pending.constant_imag,
                    state->julia_dem_pending.max_iterations,
                    state->julia_dem_pending.escape_radius_squared);
            }
        } else if (frame->render_save_next_graphic) {
            fractus_graphic_metadata metadata = fractus_graphic_metadata_from_julia_dem(
                &state->julia_dem_params,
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
                fractus_app_log("runtime: julia dem save failed");
                state->running = 0;
            }
        }
    }
    if (state->running && !frame->render_aborted && (state->drawing_footer_visible || state->zone_selection.active || state->graphic_metadata_panel_visible)) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: julia dem selection overlay failed");
            state->running = 0;
        } else {
            if (state->drawing_footer_visible) {
                (void)fractus_app_draw_drawing_footer_ex(
                    &state->zone_overlay_framebuffer,
                    &state->fonts,
                    state->playback.active ?
                    "ESC: salir - Espacio: pausa/reanudar - G: grabar fotograma\nF: flujo de paleta - M: metadatos - I: información" :
                    "ESC: menú - G: grabar - S: sel. zona - derecho: desplazar - rueda: zoom\nZ/X: avanzar/retroceder nivel zoom - M: metadatos - F/Del: flujo paleta - +/-: velocidad flujo - I: información",
                    state->last_saved_filename,
                    1);
            }
            if (state->zone_selection.active) {
                (void)fractus_app_draw_zone_selection_overlay(&state->platform, &state->zone_overlay_framebuffer, &state->ui, &state->zone_selection);
            }
            if (state->graphic_metadata_panel_visible) {
                fractus_graphic_metadata metadata = fractus_graphic_metadata_from_julia_dem(
                    &state->julia_dem_params,
                    state->core.drawing_framebuffer.size.width,
                    state->core.drawing_framebuffer.size.height);
                (void)fractus_app_draw_graphic_metadata_panel(&state->zone_overlay_framebuffer, &state->fonts, &metadata, state->drawing_footer_visible);
            }
            state->present_framebuffer = &state->zone_overlay_framebuffer;
            state->present_is_drawing = 1;
        }
    }
}
