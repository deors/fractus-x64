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

void fractus_app_draw_lorenz(fractus_app_state *state, fractus_drawing_frame *frame)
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
            state->lorenz_needs_render = 1;
        }
    }
    if (state->running) {
        if (state->lorenz_needs_render) {
            state->render_started_ms = fractus_platform_get_ticks_ms(&state->platform);
            if (fractus_app_render_lorenz(
                    &state->platform,
                    &state->core.drawing_framebuffer,
                    &state->fonts,
                    &state->lorenz_params,
                    &frame->render_save_next_graphic,
                    state->runtime_error_message,
                    sizeof(state->runtime_error_message),
                    state->last_saved_filename,
                    sizeof(state->last_saved_filename),
                    state->config.graphic_output_format) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: lorenz render failed");
                state->running = 0;
            } else {
                state->lorenz_needs_render = 0;
                fractus_app_note_render_time(&state->platform, state->render_started_ms, &state->last_render_ms, &state->has_render_time);
            }
        } else if (frame->render_save_next_graphic) {
            fractus_graphic_metadata metadata = fractus_graphic_metadata_from_lorenz(
                &state->lorenz_params,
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
                fractus_app_log("runtime: lorenz save failed");
                state->running = 0;
            }
        }
    }
    if (state->running && (state->drawing_footer_visible || state->graphic_metadata_panel_visible)) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: lorenz overlay copy failed");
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
                fractus_graphic_metadata metadata = fractus_graphic_metadata_from_lorenz(
                    &state->lorenz_params,
                    state->core.drawing_framebuffer.size.width,
                    state->core.drawing_framebuffer.size.height);
                (void)fractus_app_draw_graphic_metadata_panel(&state->zone_overlay_framebuffer, &state->fonts, &metadata, state->drawing_footer_visible);
            }
            state->present_framebuffer = &state->zone_overlay_framebuffer;
            state->present_is_drawing = 1;
        }
    }
}
