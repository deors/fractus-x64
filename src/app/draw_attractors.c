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

#include "core/plane.h"

static int handle_henon_zoom(fractus_app_state *state, const fractus_framebuffer *fb)
{
    fractus_henon_window next = state->henon_visible;
    fractus_app_zoom_history *history = &state->zoom_history;
    const fractus_ui_context *ui = &state->ui;
    if (!history->count) return 0;

    uint32_t key = ui->key_press_pending ? ui->key_pressed : 0;
    if (key == 'x' || key == 'X' || key == 'z' || key == 'Z') {
        int moved = (key == 'x' || key == 'X')
            ? fractus_app_zoom_history_back(history, &next.xmin, &next.xmax, &next.ymin, &next.ymax, NULL)
            : fractus_app_zoom_history_forward(history, &next.xmin, &next.xmax, &next.ymin, &next.ymax, NULL);
        if (!moved) return 0;
        state->zone_selection.active = 0;
        state->zone_selection.has_first_corner = 0;
    } else {
        fractus_point_i32 pixel;
        int changed = fractus_app_handle_zone_selection_input(&state->platform, fb, ui,
            &next.xmin, &next.xmax, &next.ymin, &next.ymax, NULL, &state->zone_selection, NULL);
        if (!changed && !state->zone_selection.active && ui->wheel_delta &&
            fractus_app_map_drawing_window_point(&state->platform, fb, ui->pointer_position, &pixel)) {
            changed = fractus_plane_zoom_at_pixel(&next.xmin, &next.xmax, &next.ymin, &next.ymax,
                fb->size.width, fb->size.height, (uint32_t)pixel.x, (uint32_t)pixel.y, ui->wheel_delta);
        }
        if (!changed || !fractus_henon_window_valid(&next) ||
            !fractus_app_zoom_history_push(history, next.xmin, next.xmax, next.ymin, next.ymax, NULL)) {
            return 0;
        }
    }
    state->henon_visible = next;
    return 1;
}

void fractus_app_draw_attractor(fractus_app_state *state, fractus_drawing_frame *frame)
{
    fractus_size_u32 previous_drawing_size = state->core.drawing_framebuffer.size;
    if (state->view != FRACTUS_APP_VIEW_HENON) {
        state->zone_selection.active = 0;
        state->zone_selection.has_first_corner = 0;
    }
    state->present_framebuffer = &state->core.drawing_framebuffer;
    state->present_is_drawing = 1;
    if (fractus_app_ensure_drawing_framebuffer_size(&state->config, &state->core.drawing_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: drawing framebuffer resize failed");
        state->running = 0;
    } else {
        if (previous_drawing_size.width != state->core.drawing_framebuffer.size.width ||
            previous_drawing_size.height != state->core.drawing_framebuffer.size.height) {
            state->attractor_needs_render = 1;
        }
    }
    if (!state->running) {
        return;
    }

    fractus_framebuffer *fb = &state->core.drawing_framebuffer;
    int henon = state->view == FRACTUS_APP_VIEW_HENON;
    if (henon && handle_henon_zoom(state, fb)) {
        state->attractor_needs_render = 1;
        state->drawing_presented_once = 0;
        state->save_next_graphic = 0;
        frame->render_save_next_graphic = 0;
        frame->save_requested_this_frame = 0;
        state->drawing_footer_visible = 0;
        state->graphic_metadata_panel_visible = 0;
    }
    fractus_henon_params current = state->henon_params;
    current.window = state->henon_visible;

    if (state->attractor_needs_render) {
        state->render_started_ms = fractus_platform_get_ticks_ms(&state->platform);
        fractus_app_render_feedback feedback;
        fractus_render_progress progress;
        fractus_app_begin_render_feedback(&feedback, &progress, &state->platform, &state->config,
            fb, &state->zone_overlay_framebuffer, &state->fonts, state->render_started_ms);
        feedback.blank_background = 1;
        fractus_status status = henon
            ? fractus_fractal_render_henon_progress(fb, &current, &progress, &state->henon_visible)
            : fractus_fractal_render_lorenz(fb, &state->lorenz_params);
        if (henon && status == FRACTUS_STATUS_INVALID_ARGUMENT) {
            /* The orbit may diverge after the initial validation sample. */
            state->attractor_fields.henon_error = 1;
            status = FRACTUS_STATUS_CANCELLED;
        }
        if (!fractus_app_finish_render(status, &feedback, FRACTUS_APP_VIEW_ATTRACTORS_CONFIG,
                &state->attractor_needs_render, &state->view, &state->save_next_graphic,
                &frame->render_save_next_graphic, &frame->save_requested_this_frame,
                &state->present_is_drawing, &state->present_framebuffer, &state->core.ui_framebuffer,
                &frame->render_aborted, &state->swallow_escape, &state->platform,
                state->render_started_ms, &state->last_render_ms, &state->has_render_time,
                "runtime: attractor render failed")) {
            state->running = 0;
            return;
        }
        if (frame->render_aborted) return;
    }
    current.window = state->henon_visible;
    if (henon && !state->zoom_history.count) {
        fractus_app_zoom_history_reset(&state->zoom_history, current.window.xmin, current.window.xmax,
            current.window.ymin, current.window.ymax, NULL);
    }
    fractus_graphic_metadata metadata = henon
        ? fractus_graphic_metadata_from_henon(&current, fb->size.width, fb->size.height)
        : fractus_graphic_metadata_from_lorenz(&state->lorenz_params, fb->size.width, fb->size.height);
    if (frame->render_save_next_graphic &&
        fractus_app_save_next_graphic_if_requested_ex(
            &state->platform, fb, &metadata, &frame->render_save_next_graphic,
            state->runtime_error_message, sizeof(state->runtime_error_message),
            state->last_saved_filename, sizeof(state->last_saved_filename),
            state->config.graphic_output_format) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: attractor save failed");
        state->running = 0;
        return;
    }
    if (state->drawing_footer_visible || state->graphic_metadata_panel_visible || state->zone_selection.active) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: attractor overlay copy failed");
            state->running = 0;
        } else {
            if (state->drawing_footer_visible) {
                (void)fractus_app_draw_drawing_footer_ex(
                    &state->zone_overlay_framebuffer,
                    &state->fonts,
                    henon ? "ESC: menú - S: seleccionar zona - rueda: zoom - X/Z: atrás/adelante\nG: grabar - M: metadatos - F/Del: flujo paleta - +/-: velocidad - I: información" :
                    "ESC o botón derecho: menú - G: grabar - M: metadatos\nF/Del: flujo paleta - +/-: velocidad flujo - I: información",
                    state->last_saved_filename,
                    henon);
            }
            if (state->zone_selection.active) {
                (void)fractus_app_draw_zone_selection_overlay(&state->platform,
                    &state->zone_overlay_framebuffer, &state->ui, &state->zone_selection);
            }
            if (state->graphic_metadata_panel_visible) {
                (void)fractus_app_draw_graphic_metadata_panel(&state->zone_overlay_framebuffer, &state->fonts, &metadata, state->drawing_footer_visible);
            }
            state->present_framebuffer = &state->zone_overlay_framebuffer;
            state->present_is_drawing = 1;
        }
    }
}
