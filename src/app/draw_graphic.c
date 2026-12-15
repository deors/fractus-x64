#include "app/palette_editor.h"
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

void fractus_app_draw_graphic(fractus_app_state *state, fractus_drawing_frame *frame)
{
    state->present_framebuffer = &state->core.drawing_framebuffer;
    state->present_is_drawing = 1;
    if (frame->render_save_next_graphic) {
        if (fractus_app_save_next_graphic_if_requested_ex(
                &state->platform,
                &state->core.drawing_framebuffer,
                state->has_loaded_graphic_metadata ? &state->loaded_graphic_metadata : NULL,
                &frame->render_save_next_graphic,
                state->runtime_error_message,
                sizeof(state->runtime_error_message),
                state->last_saved_filename,
                sizeof(state->last_saved_filename),
                state->config.graphic_output_format) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: loaded graphic save failed");
            state->running = 0;
        }
    }
    if (state->running && (state->drawing_footer_visible || (state->has_loaded_graphic_metadata && state->graphic_metadata_panel_visible))) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: graphic overlay copy failed");
            state->running = 0;
        } else {
            if (state->drawing_footer_visible) {
                char footer_buf[256];
                const char *footer_text;

                if (state->last_saved_filename[0] != '\0') {
                    (void)snprintf(
                        footer_buf,
                        sizeof(footer_buf),
                        state->has_loaded_graphic_metadata
                            ? "Grabado %s - ESC o botón derecho: menú - G: grabar - M: metadatos\nF/Del: flujo paleta - +/-: velocidad flujo - I: información"
                            : "Grabado %s - ESC o botón derecho: menú - G: grabar\nF/Del: flujo paleta - +/-: velocidad flujo - I: información",
                        state->last_saved_filename);
                    footer_text = footer_buf;
                } else {
                    footer_text = state->has_loaded_graphic_metadata
                        ? "ESC o botón derecho: menú - G: grabar - M: metadatos\nF/Del: flujo paleta - +/-: velocidad flujo - I: información"
                        : "ESC o botón derecho: menú - G: grabar\nF/Del: flujo paleta - +/-: velocidad flujo - I: información";
                }
                (void)fractus_app_draw_drawing_footer(&state->zone_overlay_framebuffer, &state->fonts, footer_text);
            }
            if (state->has_loaded_graphic_metadata && state->graphic_metadata_panel_visible) {
                if (fractus_app_draw_graphic_metadata_panel(&state->zone_overlay_framebuffer, &state->fonts, &state->loaded_graphic_metadata, state->drawing_footer_visible) != FRACTUS_STATUS_OK) {
                    fractus_app_log("runtime: metadata panel render failed");
                    state->running = 0;
                }
            }
            state->present_framebuffer = &state->zone_overlay_framebuffer;
        }
    }
}

void fractus_app_draw_palette(fractus_app_state *state)
{
    if (fractus_app_run_palette_view(
            &state->core.ui_framebuffer,
            &state->core.drawing_framebuffer,
            &state->fonts,
            &state->ui,
            &state->view) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: palette view render failed");
        state->running = 0;
    }
}
