#include "app/palette_editor.h"
#include "app/display.h"
#include "app/dispatch.h"
#include "app/julia_playback.h"
#include <stdio.h>
#include <string.h>
#include "app/navigation.h"
#include "app/dialogs.h"
#include "app/palette_flow.h"
#include "app/render.h"
#include "app/hud.h"
#include "app/zoom.h"

int fractus_app_run(void)
{
    fractus_app_state storage = {0};
    fractus_app_state *state = &storage;
    const fractus_platform_config platform_config = {
        "Fractus x64",
        "Fractus",
        {640u, 480u}
    };

    memset(&state->fonts, 0, sizeof(state->fonts));
    memset(&state->zone_overlay_framebuffer, 0, sizeof(state->zone_overlay_framebuffer));
    memset(&state->config, 0, sizeof(state->config));
    memset(&state->config_draft, 0, sizeof(state->config_draft));
    memset(&state->iterations_field, 0, sizeof(state->iterations_field));
    memset(&state->escape_radius_field, 0, sizeof(state->escape_radius_field));
    memset(&state->biomorph_iterations_field, 0, sizeof(state->biomorph_iterations_field));
    memset(&state->biomorph_radius_field, 0, sizeof(state->biomorph_radius_field));
    memset(&state->biomorph_cutoff_field, 0, sizeof(state->biomorph_cutoff_field));
    memset(&state->plasma_rect_seed_field, 0, sizeof(state->plasma_rect_seed_field));
    memset(&state->plasma_fractint_seed_field, 0, sizeof(state->plasma_fractint_seed_field));
    memset(&state->plasma_fractint_grain_field, 0, sizeof(state->plasma_fractint_grain_field));
    memset(&state->plasma_circ_seed_field, 0, sizeof(state->plasma_circ_seed_field));
    memset(&state->plasma_rect_dispersion_field, 0, sizeof(state->plasma_rect_dispersion_field));
    memset(&state->plasma_circ_count_field, 0, sizeof(state->plasma_circ_count_field));
    memset(&state->plasma_circ_radius_field, 0, sizeof(state->plasma_circ_radius_field));
    memset(&state->palette_red_field, 0, sizeof(state->palette_red_field));
    memset(&state->palette_green_field, 0, sizeof(state->palette_green_field));
    memset(&state->palette_blue_field, 0, sizeof(state->palette_blue_field));
    memset(&state->mandelbrot_fields, 0, sizeof(state->mandelbrot_fields));
    memset(&state->mandelbrot_dem_fields, 0, sizeof(state->mandelbrot_dem_fields));
    memset(&state->julia_fields, 0, sizeof(state->julia_fields));
    memset(&state->julia_dem_fields, 0, sizeof(state->julia_dem_fields));
    memset(&state->biomorph_fields, 0, sizeof(state->biomorph_fields));
    memset(&state->plasma_fields, 0, sizeof(state->plasma_fields));
    memset(&state->attractor_fields, 0, sizeof(state->attractor_fields));
    memset(&state->zone_selection, 0, sizeof(state->zone_selection));
    fractus_app_zoom_history_clear(&state->zoom_history);
    state->plane_drag_active = 0;
    state->plane_drag_moved = 0;
    state->plane_drag_view = FRACTUS_APP_VIEW_MAIN_MENU;
    state->plane_drag_pixel.x = 0;
    state->plane_drag_pixel.y = 0;
    memset(&state->loaded_graphic_metadata, 0, sizeof(state->loaded_graphic_metadata));
    state->has_loaded_graphic_metadata = 0;
    state->graphic_metadata_panel_visible = 0;
    state->drawing_footer_visible = 0;
    memset(state->graphic_files, 0, sizeof(state->graphic_files));
    memset(state->palette_files, 0, sizeof(state->palette_files));
    memset(state->cfg_path, 0, sizeof(state->cfg_path));
    memset(state->runtime_error_message, 0, sizeof(state->runtime_error_message));
    memset(state->selected_graphic_path, 0, sizeof(state->selected_graphic_path));
    state->attractor_selected_method = FRACTUS_APP_ATTRACTOR_METHOD_NONE;
    state->palette_original_color = fractus_app_rgb8(0u, 0u, 0u);
    state->palette_pending_color = fractus_app_rgb8(0u, 0u, 0u);
    state->palette_copy_color = fractus_app_rgb8(0u, 0u, 0u);
    state->palette_selected_index = FRACTUS_PALETTE_OFFSET;
    state->palette_copy_source_index = FRACTUS_PALETTE_OFFSET;
    state->palette_gradient_first_index = FRACTUS_PALETTE_OFFSET;
    state->save_next_graphic = 0;
    state->swallow_escape = 0;
    state->drawing_presented_once = 0;
    memset(state->last_saved_filename, 0, sizeof(state->last_saved_filename));
    state->mandelbrot_needs_render = 1;
    state->mandelbrot_dem_needs_render = 1;
    state->julia_needs_render = 1;
    state->julia_dem_needs_render = 1;
    state->biomorph_needs_render = 1;
    state->plasma_rectangular_needs_render = 1;
    state->plasma_fractint_needs_render = 1;
    state->plasma_circular_needs_render = 1;
    state->mountains = (fractus_mountain_dialog){0};
    state->newton = (fractus_newton_dialog){0};
    state->ferns = (fractus_fern_dialog){0};
    state->honda = (fractus_honda_dialog){0};
    state->flow_cache = (fractus_flow_cache){0};
    state->attractor_visible = (fractus_attractor_window){0};
    state->henon_params = (fractus_attractor_2d_params){1.4, 0.3, 0, 0, 1000u, 100000u, 1u, 255u, {0}, FRACTUS_MAP_HENON, 0, 0, 0, 0, 0, 0, 0};
    state->attractor_needs_render = 1;
    fractus_app_clear_palette_flow(
        &state->palette_flow_active,
        &state->palette_flow_rate,
        &state->palette_flow_forward,
        &state->palette_flow_wait);
    state->drawing_hud_visible = 0;
    state->has_render_time = 0;
    state->last_render_ms = 0u;
    state->frame_fps = 0.0;
    state->previous_frame_ms = 0u;
    state->render_started_ms = 0u;
    state->save_feedback_frames = 0u;
    state->config_notice = 0;
    fractus_app_log("startup: begin");

    if (fractus_platform_init(&state->platform, &platform_config) != FRACTUS_STATUS_OK) {
        fractus_app_log("startup: platform init failed");
        return 1;
    }

    if (fractus_app_buffers_init(&state->core, platform_config.logical_size) != FRACTUS_STATUS_OK) {
        fractus_app_log("startup: core init failed");
        fractus_platform_shutdown(&state->platform);
        return 1;
    }

    if (fractus_ui_init(&state->ui, platform_config.logical_size) != FRACTUS_STATUS_OK) {
        fractus_app_log("startup: ui init failed");
        fractus_app_buffers_shutdown(&state->core);
        fractus_platform_shutdown(&state->platform);
        return 1;
    }

    if (fractus_formats_resolve_path(&state->platform, "fractus.fon", state->font_path, sizeof(state->font_path)) != FRACTUS_STATUS_OK) {
        fractus_app_log("startup: fractus.fon not found, continuing without fonts");
    } else if (fractus_font_library_load_archive(&state->fonts, state->font_path) != FRACTUS_STATUS_OK) {
        fractus_app_log("startup: failed loading fractus.fon, continuing without fonts");
    } else {
        fractus_app_log("startup: fonts loaded");
    }

    if (fractus_app_load_assets(
            &state->platform,
            &state->core.drawing_framebuffer,
            &state->mandelbrot_params,
            &state->julia_params,
            &state->biomorph_params,
            &state->plasma_rectangular_params,
            &state->plasma_circular_params,
            &state->plasma_fractint_params,
            &state->config,
            state->cfg_path,
            sizeof(state->cfg_path),
            &state->config_notice) != FRACTUS_STATUS_OK) {
        fractus_app_log("startup: failed loading config, using defaults");
        if (fractus_config_init_default(&state->config) == FRACTUS_STATUS_OK) {
            (void)fractus_app_apply_config(&state->core.drawing_framebuffer, &state->config);
        }
        if (fractus_formats_resolve_write_path(&state->platform, "fractus.cfg", state->cfg_path, sizeof(state->cfg_path)) != FRACTUS_STATUS_OK) {
            state->cfg_path[0] = '\0';
        }
    }
    fractus_app_reset_fractal_parameters(
        &state->mandelbrot_params,
        &state->mandelbrot_dem_params,
        &state->julia_params,
        &state->julia_dem_params,
        &state->biomorph_params,
        &state->plasma_rectangular_params,
        &state->plasma_circular_params,
        &state->plasma_fractint_params,
        &state->lorenz_params,
        &state->config);
    fractus_app_install_ui_system_palette(&state->core.ui_framebuffer);

    if (state->config_notice == 1) {
        state->view = FRACTUS_APP_VIEW_CONFIG_FORMAT_NOTICE;
    } else if (state->config_notice < 0) {
        (void)fractus_app_set_message(
            state->runtime_error_message,
            sizeof(state->runtime_error_message),
            (state->config_notice == -2)
                ? "No se ha podido crear fractus.cfg."
                : "No se ha podido renombrar fractus.cfg.");
        state->view = FRACTUS_APP_VIEW_ERROR;
    } else {
        state->view = FRACTUS_APP_VIEW_MAIN_MENU;
    }
    state->running = 1;
    state->graphic_file_count = 0u;
    state->graphic_file_page = 0u;
    state->palette_file_count = 0u;
    state->palette_file_page = 0u;

    while (state->running) {
        uint64_t now_ms = fractus_platform_get_ticks_ms(&state->platform);

        if (state->previous_frame_ms != 0u && now_ms > state->previous_frame_ms) {
            state->frame_fps = 1000.0 / (double)(now_ms - state->previous_frame_ms);
        }
        state->previous_frame_ms = now_ms;
        state->present_framebuffer = &state->core.ui_framebuffer;
        state->present_is_drawing = 0;
        fractus_ui_begin_frame(&state->ui);

        do {
            if (fractus_platform_poll_event(&state->platform, &state->event, &state->has_event) != FRACTUS_STATUS_OK) {
                state->running = 0;
                break;
            }

            if (!state->has_event) {
                break;
            }

            if (state->swallow_escape &&
                (state->event.type == FRACTUS_PLATFORM_EVENT_KEY_DOWN || state->event.type == FRACTUS_PLATFORM_EVENT_KEY_UP) &&
                state->event.data.key.keycode == (uint32_t)FRACTUS_PLATFORM_KEY_ESCAPE) {
                if (state->event.type == FRACTUS_PLATFORM_EVENT_KEY_UP) {
                    state->swallow_escape = 0;
                }
                continue;
            }

            if (fractus_ui_handle_platform_event(&state->ui, &state->event) != FRACTUS_STATUS_OK) {
                state->running = 0;
                break;
            }
        } while (state->has_event);

        if (state->ui.quit_requested) {
            state->running = 0;
        }

        fractus_app_dispatch(state);

        if (!state->running) {
            break;
        }

        if (state->present_is_drawing &&
            state->present_framebuffer != &state->core.drawing_framebuffer &&
            memcmp(&state->present_framebuffer->palette, &state->core.drawing_framebuffer.palette, sizeof(state->present_framebuffer->palette)) != 0) {
            state->present_framebuffer->palette = state->core.drawing_framebuffer.palette;
            state->present_framebuffer->palette_dirty = 1;
            state->present_framebuffer->pixels_dirty = 1;
            state->present_framebuffer->chrome_overlay = 0;
        }

        if (state->present_is_drawing && (state->drawing_hud_visible || state->save_feedback_frames > 0u)) {
            if (state->present_framebuffer == &state->core.drawing_framebuffer) {
                if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
                    fractus_app_log("runtime: drawing overlay copy failed");
                    state->running = 0;
                    break;
                }
                state->present_framebuffer = &state->zone_overlay_framebuffer;
            }
            if (state->drawing_hud_visible) {
                fractus_app_drawing_hud hud;

                fractus_app_fill_drawing_hud(
                    state->view,
                    &state->platform,
                    &state->core.drawing_framebuffer,
                    &state->ui,
                    &state->mandelbrot_params,
                    &state->mandelbrot_dem_params,
                    &state->julia_params,
                    &state->julia_dem_params,
                    &state->biomorph_params,
                    &state->plasma_rectangular_params,
                    &state->plasma_circular_params,
                    &state->lorenz_params,
                    &state->loaded_graphic_metadata,
                    state->has_loaded_graphic_metadata,
                    state->last_render_ms,
                    state->has_render_time,
                    state->frame_fps,
                    &hud);
                if (fractus_app_draw_drawing_hud(state->present_framebuffer, &state->fonts, &hud) != FRACTUS_STATUS_OK) {
                    fractus_app_log("runtime: drawing hud failed");
                    state->running = 0;
                    break;
                }
            }
            if (state->save_feedback_frames > 0u) {
                if (fractus_app_draw_save_feedback(state->present_framebuffer, state->save_feedback_frames) != FRACTUS_STATUS_OK) {
                    fractus_app_log("runtime: save feedback failed");
                    state->running = 0;
                    break;
                }
                --state->save_feedback_frames;
            }
        }

        if (fractus_framebuffer_sync_rgba(state->present_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: framebuffer sync failed");
            state->running = 0;
            break;
        }

        fractus_app_paint_palette_overlay(state->present_framebuffer);

        state->surface.width = state->present_framebuffer->size.width;
        state->surface.height = state->present_framebuffer->size.height;
        state->surface.pitch_bytes = state->present_framebuffer->rgba_pitch_bytes;
        state->surface.pixel_format = FRACTUS_PLATFORM_PIXEL_FORMAT_RGBA8888;
        state->surface.present_mode = state->present_is_drawing
            ? FRACTUS_PLATFORM_PRESENT_MODE_DRAWING
            : FRACTUS_PLATFORM_PRESENT_MODE_UI;
        state->surface.pixels = state->present_framebuffer->rgba_pixels;

        if (fractus_app_configure_platform_for_present(
                &state->platform,
                &state->config,
                state->present_is_drawing) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: video mode change failed");
            state->running = 0;
            break;
        }

        if (fractus_platform_present(&state->platform, &state->surface) != FRACTUS_STATUS_OK) {
            fractus_framebuffer_end_chrome(state->present_framebuffer);
            fractus_app_log("runtime: present failed");
            (void)fractus_platform_set_video_mode(
                &state->platform,
                platform_config.logical_size,
                0,
                FRACTUS_PLATFORM_WINDOW_FIT_INTEGER);
            (void)fractus_app_set_message(
                state->runtime_error_message,
                sizeof(state->runtime_error_message),
                "No se puede presentar el dibujo con el modo de video seleccionado.");
            state->view = FRACTUS_APP_VIEW_ERROR;
            continue;
        }

        fractus_framebuffer_end_chrome(state->present_framebuffer);

        if (state->present_is_drawing) {
            state->drawing_presented_once = 1;
        }

        if (state->playback.active && state->present_is_drawing &&
            !state->playback.paused && !state->playback.finished) {
            uint32_t n = state->playback.frame;
            uint32_t period = (n + 1u) * 1000u / FRACTUS_JULIA_FPS - n * 1000u / FRACTUS_JULIA_FPS;
            uint64_t elapsed = fractus_platform_get_ticks_ms(&state->platform) - now_ms;
            if (elapsed < period) {
                fractus_platform_sleep_ms(period - (uint32_t)elapsed);
            }
        } else {
            fractus_platform_sleep_ms(16u);
        }
    }

    if (state->playback.active) fractus_app_stop_julia_playback(state, state->view);
    fractus_duffing_cache_clear(&state->duffing_cache);
    fractus_map_stop_trail(NULL, &state->map_trail);
    fractus_terrain_clear(&state->mountains.terrain);
    fractus_honda_clear(&state->honda.cache);
    fractus_flow_cache_clear(&state->flow_cache);
    fractus_font_library_shutdown(&state->fonts);
    fractus_framebuffer_shutdown(&state->zone_overlay_framebuffer);
    fractus_ui_shutdown(&state->ui);
    fractus_app_buffers_shutdown(&state->core);
    fractus_platform_shutdown(&state->platform);
    fractus_app_log("shutdown: end");
    return 0;
}
