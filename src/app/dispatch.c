#include "app/file_browser.h"
#include "app/palette_editor.h"
#include "app/display.h"
#include "app/dispatch.h"
#include "app/julia_playback.h"
#include "app/animation_config.h"
#include <stdio.h>
#include <string.h>
#include "app/navigation.h"
#include "app/dialogs.h"
#include "app/palette_flow.h"
#include "app/render.h"
#include "app/hud.h"
#include "app/zoom.h"

static void fractus_app_dispatch_drawing(fractus_app_state *state)
{
    fractus_drawing_frame current = {state->save_next_graphic, state->save_next_graphic, 0};
    fractus_drawing_frame *frame = &current;

    if (fractus_app_view_is_generated_drawing(state->view) &&
        state->save_next_graphic &&
        !state->drawing_presented_once) {
        frame->render_save_next_graphic = 0;
        frame->save_requested_this_frame = 0;
    }

    {
        int right_click = state->ui.press_pending && state->ui.press_event.buttons.right;
        int escape_pressed = state->ui.key_press_pending && state->ui.key_pressed == 27u;
        int selection_cancelled = 0;

        if (fractus_app_view_supports_zone_selection(state->view) &&
            state->zone_selection.active &&
            (escape_pressed || right_click)) {
            state->zone_selection.active = 0;
            state->zone_selection.has_first_corner = 0;
            selection_cancelled = 1;
        } else if (escape_pressed ||
            (fractus_app_view_uses_projection(state->view) && fractus_app_projection_right_click(state)) ||
            (right_click && !fractus_app_view_supports_zone_selection(state->view))) {
            state->zone_selection.active = 0;
            state->zone_selection.has_first_corner = 0;
            fractus_app_clear_palette_flow(
                &state->palette_flow_active,
                &state->palette_flow_rate,
                &state->palette_flow_forward,
                &state->palette_flow_wait);
            state->view = FRACTUS_APP_VIEW_MAIN_MENU;
        }

        if (fractus_app_view_supports_zone_selection(state->view) && !fractus_app_view_uses_projection(state->view)) {
            if (fractus_app_ensure_drawing_framebuffer_size(
                    &state->config,
                    &state->core.drawing_framebuffer,
                    &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: drawing framebuffer resize failed");
                state->running = 0;
            } else if (fractus_app_handle_plane_pointer(
                    state->view,
                    &state->platform,
                    &state->core.drawing_framebuffer,
                    &state->ui,
                    &state->zone_selection,
                    selection_cancelled,
                    &state->zoom_history,
                    &state->plane_drag_active,
                    &state->plane_drag_moved,
                    &state->plane_drag_view,
                    &state->plane_drag_pixel,
                    &state->mandelbrot_params,
                    &state->mandelbrot_dem_params,
                    &state->julia_params,
                    &state->julia_dem_params,
                    &state->biomorph_params,
                    &state->mandelbrot_needs_render,
                    &state->mandelbrot_dem_needs_render,
                    &state->julia_needs_render,
                    &state->julia_dem_needs_render,
                    &state->biomorph_needs_render)) {
                state->drawing_presented_once = 0;
                state->save_next_graphic = 0;
                frame->render_save_next_graphic = 0;
                frame->save_requested_this_frame = 0;
            }
        } else if (state->plane_drag_active) {
            fractus_app_commit_plane_drag(
                &state->plane_drag_active,
                &state->plane_drag_moved,
                state->plane_drag_view,
                &state->zoom_history,
                &state->mandelbrot_params,
                &state->mandelbrot_dem_params,
                &state->julia_params,
                &state->julia_dem_params,
                &state->biomorph_params);
        }
    }

    if (state->ui.key_press_pending &&
        (fractus_app_view_is_generated_drawing(state->view) || state->view == FRACTUS_APP_VIEW_GRAPHIC)) {
        int has_assigned_action = 0;
        uint32_t k = state->ui.key_pressed;

        if (k == 27u || (state->playback.active && (k == ' ' || k == 'v' || k == 'V'))) {
            has_assigned_action = 1;
        } else if (state->view == FRACTUS_APP_VIEW_HONDA && (k == 'a' || k == 'A')) {
            has_assigned_action = 1;
            if (!state->ui.key_press_repeat) {
                fractus_honda_dialog *d = &state->honda;
                if (!d->cycling_seasons && d->draft.growth >= 1) {
                    d->draft.growth = 0;
                    state->attractor_needs_render = 1;
                }
                d->growing = !d->growing;
                d->last_growth_ms = fractus_platform_get_ticks_ms(&state->platform);
            }
        } else if (state->view == FRACTUS_APP_VIEW_ATTRACTOR_2D &&
                   state->attractor_selected_method == FRACTUS_APP_ATTRACTOR_METHOD_DUFFING &&
                   !state->duffing_params.continuous && (k == 'p' || k == 'P')) {
            has_assigned_action = 1;
            if (!state->ui.key_press_repeat) {
                state->map_animating = 0;
                fractus_map_stop_trail(&state->core.drawing_framebuffer, &state->map_trail);
                state->phase_animating = !state->phase_animating;
                state->phase_last_ms = fractus_platform_get_ticks_ms(&state->platform);
            }
        } else if (state->view == FRACTUS_APP_VIEW_ATTRACTOR_2D && (k == 'a' || k == 'A')) {
            has_assigned_action = 1;
            if (!state->ui.key_press_repeat) {
                state->phase_animating = 0;
                state->map_animating = !state->map_animating;
                if (!state->map_animating)
                    fractus_map_stop_trail(&state->core.drawing_framebuffer, &state->map_trail);
            }
        } else if (state->view == FRACTUS_APP_VIEW_ATTRACTOR_3D && (k == 'a' || k == 'A')) {
            has_assigned_action = 1;
            if (!state->ui.key_press_repeat) {
                fractus_flow_reset_trail(&state->flow_cache);
                state->flow_animating = !state->flow_animating;
                state->attractor_needs_render = 1;
            }
        } else if (k == 'f' || k == 'F') {
            has_assigned_action = 1;
        } else if (k == 'g' || k == 'G') {
            has_assigned_action = 1;
        } else if (k == 'm' || k == 'M') {
            if (fractus_app_view_is_generated_drawing(state->view) ||
                (state->view == FRACTUS_APP_VIEW_GRAPHIC && state->has_loaded_graphic_metadata)) {
                has_assigned_action = 1;
            }
        } else if (k == 's' || k == 'S') {
            if (fractus_app_view_supports_zone_selection(state->view)) {
                has_assigned_action = 1;
            }
        } else if (k == 'i' || k == 'I') {
            has_assigned_action = 1;
        } else if (k == 'h' || k == 'H') {
            has_assigned_action = 1;
        } else if (fractus_app_key_adjusts_palette_flow(k)) {
            has_assigned_action = 1;
        } else if ((k == 'x' || k == 'X' || k == 'z' || k == 'Z') &&
                   fractus_app_view_supports_zone_selection(state->view)) {
            has_assigned_action = 1;
        }

        if (!has_assigned_action) {
            state->drawing_footer_visible = 1;
        }
    }

    if (state->ui.key_press_pending &&
        (state->ui.key_pressed == 'f' || state->ui.key_pressed == 'F') &&
        (fractus_app_view_is_generated_drawing(state->view) || state->view == FRACTUS_APP_VIEW_GRAPHIC)) {
        state->palette_flow_active = !state->palette_flow_active;
    }

    if (state->ui.key_press_pending &&
        !state->ui.key_press_repeat &&
        (fractus_app_view_is_generated_drawing(state->view) || state->view == FRACTUS_APP_VIEW_GRAPHIC)) {
        if (fractus_app_key_is_palette_faster(state->ui.key_pressed)) {
            if (state->palette_flow_rate < FRACTUS_APP_PALETTE_FLOW_RATE_MAX) {
                ++state->palette_flow_rate;
                state->palette_flow_wait = 0u;
            }
        } else if (fractus_app_key_is_palette_slower(state->ui.key_pressed)) {
            if (state->palette_flow_rate > FRACTUS_APP_PALETTE_FLOW_RATE_MIN) {
                --state->palette_flow_rate;
                state->palette_flow_wait = 0u;
            }
        } else if (state->ui.key_pressed == (uint32_t)FRACTUS_PLATFORM_KEY_BACKSPACE) {
            state->palette_flow_forward = !state->palette_flow_forward;
            state->palette_flow_wait = 0u;
        }
    }

    if (state->ui.key_press_pending &&
        (state->ui.key_pressed == 'm' || state->ui.key_pressed == 'M') &&
        (fractus_app_view_is_generated_drawing(state->view) ||
         (state->view == FRACTUS_APP_VIEW_GRAPHIC && state->has_loaded_graphic_metadata))) {
        state->graphic_metadata_panel_visible = !state->graphic_metadata_panel_visible;
    }

    if (state->ui.key_press_pending &&
        (state->ui.key_pressed == 'g' || state->ui.key_pressed == 'G') &&
        (fractus_app_view_is_generated_drawing(state->view) || state->view == FRACTUS_APP_VIEW_GRAPHIC)) {
        state->save_next_graphic = 1;
        frame->render_save_next_graphic = 1;
        frame->save_requested_this_frame = 1;
    }

    if (state->ui.key_press_pending &&
        (state->ui.key_pressed == 'i' || state->ui.key_pressed == 'I') &&
        (fractus_app_view_is_generated_drawing(state->view) || state->view == FRACTUS_APP_VIEW_GRAPHIC)) {
        state->drawing_hud_visible = !state->drawing_hud_visible;
    }

    if (state->ui.key_press_pending &&
        (state->ui.key_pressed == 'h' || state->ui.key_pressed == 'H') &&
        (fractus_app_view_is_generated_drawing(state->view) || state->view == FRACTUS_APP_VIEW_GRAPHIC)) {
        state->drawing_footer_visible = !state->drawing_footer_visible;
    }

    if (state->ui.key_press_pending &&
        (state->ui.key_pressed == 'x' || state->ui.key_pressed == 'X' ||
         state->ui.key_pressed == 'z' || state->ui.key_pressed == 'Z') &&
        fractus_app_view_supports_zone_selection(state->view)) {
        if (state->plane_drag_active) {
            fractus_app_commit_plane_drag(
                &state->plane_drag_active,
                &state->plane_drag_moved,
                state->plane_drag_view,
                &state->zoom_history,
                &state->mandelbrot_params,
                &state->mandelbrot_dem_params,
                &state->julia_params,
                &state->julia_dem_params,
                &state->biomorph_params);
        }
    }

    if (state->ui.key_press_pending &&
        (state->ui.key_pressed == 'x' || state->ui.key_pressed == 'X' ||
         state->ui.key_pressed == 'z' || state->ui.key_pressed == 'Z') &&
        fractus_app_view_supports_zone_selection(state->view) &&
        !fractus_app_view_uses_projection(state->view) &&
        fractus_app_recall_zoom_history(
            &state->zoom_history,
            state->ui.key_pressed == 'z' || state->ui.key_pressed == 'Z',
            state->view,
            &state->mandelbrot_params,
            &state->mandelbrot_dem_params,
            &state->julia_params,
            &state->julia_dem_params,
            &state->biomorph_params,
            &state->mandelbrot_needs_render,
            &state->mandelbrot_dem_needs_render,
            &state->julia_needs_render,
            &state->julia_dem_needs_render,
            &state->biomorph_needs_render)) {
        state->zone_selection.active = 0;
        state->zone_selection.has_first_corner = 0;
        state->drawing_presented_once = 0;
        state->save_next_graphic = 0;
        frame->render_save_next_graphic = 0;
        frame->save_requested_this_frame = 0;
        state->drawing_footer_visible = 0;
        state->graphic_metadata_panel_visible = 0;
    }

    if (state->playback.active) {
        fractus_app_update_julia_playback(state);
    }
    if (state->view == FRACTUS_APP_VIEW_MANDELBROT) {
        fractus_app_draw_mandelbrot(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_MANDELBROT_DEM) {
        fractus_app_draw_mandelbrot_dem(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_JULIA) {
        fractus_app_draw_julia(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_JULIA_DEM) {
        fractus_app_draw_julia_dem(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_BIOMORPH) {
        fractus_app_draw_biomorph(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_PLASMA_RECTANGULAR) {
        fractus_app_draw_rectangular(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_PLASMA_FRACTINT) {
        fractus_app_draw_fractint(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_PLASMA_CIRCULAR) {
        fractus_app_draw_circular(state, frame);
    } else if (fractus_app_view_uses_projection(state->view)) {
        fractus_app_draw_projection(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_GRAPHIC) {
        fractus_app_draw_graphic(state, frame);
    } else if (state->view == FRACTUS_APP_VIEW_PALETTE) {
        fractus_app_draw_palette(state);
    }

    if (state->running && state->playback.active && !frame->render_aborted &&
        (state->view == FRACTUS_APP_VIEW_JULIA || state->view == FRACTUS_APP_VIEW_JULIA_DEM)) {
        fractus_app_record_julia_frame(state);
    }
    if (state->runtime_error_message[0] != '\0') {
        state->view = FRACTUS_APP_VIEW_ERROR;
    } else if (frame->save_requested_this_frame && frame->render_save_next_graphic == 0) {
        state->save_next_graphic = 0;
        state->save_feedback_frames = 8u;
    }
}

static void fractus_app_transition(fractus_app_state *state, fractus_app_view previous_view)
{
    if (previous_view == FRACTUS_APP_VIEW_HONDA && state->view != previous_view) {
        state->honda.growing = state->honda.cycling_seasons = 0;
        state->honda.draft.season_phase = 0;
        state->honda.draft.growth = 1;
        fractus_honda_clear(&state->honda.cache);
    }
    if (state->view == FRACTUS_APP_VIEW_MOUNTAIN_CONFIG && previous_view != state->view)
        fractus_mountains_open(&state->mountains);
    if (previous_view == FRACTUS_APP_VIEW_ATTRACTOR_2D && state->view != previous_view) {
        state->phase_animating = 0;
        fractus_duffing_cache_clear(&state->duffing_cache);
        state->map_animating = 0;
        fractus_map_stop_trail(&state->core.drawing_framebuffer, &state->map_trail);
    }
    if (previous_view == FRACTUS_APP_VIEW_ATTRACTOR_3D && state->view != previous_view) {
        state->flow_animating = 0;
        fractus_flow_cache_clear(&state->flow_cache);
    }
    if (state->view == FRACTUS_APP_VIEW_FRACTALS_ANIMATION_CONFIG && previous_view != state->view) {
        state->animation_page = FRACTUS_JULIA_LINEAR;
    }
    if (state->view == FRACTUS_APP_VIEW_JULIA_ANIMATION && previous_view != state->view) {
        state->animation_return_view = previous_view;
        state->animation_page = FRACTUS_JULIA_PATH_COUNT;
        memcpy(state->config_draft.julia_animations, state->config.julia_animations,
               sizeof(state->config.julia_animations));
    }
    if (state->playback.active && state->view != FRACTUS_APP_VIEW_JULIA &&
        state->view != FRACTUS_APP_VIEW_JULIA_DEM) {
        fractus_app_stop_julia_playback(state, previous_view);
    }

    if ((previous_view == FRACTUS_APP_VIEW_GRAPHIC ||
         previous_view == FRACTUS_APP_VIEW_CHANGE_GRAPHIC_PALETTE_PALETTE) &&
        state->view != FRACTUS_APP_VIEW_GRAPHIC &&
        state->view != FRACTUS_APP_VIEW_CHANGE_GRAPHIC_PALETTE_PALETTE) {
        state->graphic_metadata_panel_visible = 0;
        state->drawing_footer_visible = 0;
        state->drawing_hud_visible = 0;
        fractus_app_restore_active_palette(
            &state->core.drawing_framebuffer,
            &state->core.ui_framebuffer,
            &state->config);
    }

    if (fractus_app_view_is_generated_drawing(previous_view) &&
        !fractus_app_view_is_generated_drawing(state->view)) {
        fractus_app_clear_palette_flow(
            &state->palette_flow_active,
            &state->palette_flow_rate,
            &state->palette_flow_forward,
            &state->palette_flow_wait);
        state->last_saved_filename[0] = '\0';
        state->graphic_metadata_panel_visible = 0;
        state->drawing_footer_visible = 0;
        state->drawing_hud_visible = 0;
        fractus_app_restore_active_palette(
            &state->core.drawing_framebuffer,
            &state->core.ui_framebuffer,
            &state->config);
    }

    if (!fractus_app_view_is_generated_drawing(previous_view) &&
        fractus_app_view_is_generated_drawing(state->view)) {
        state->drawing_presented_once = 0;
        state->has_render_time = 0;
        fractus_app_clear_palette_flow(
            &state->palette_flow_active,
            &state->palette_flow_rate,
            &state->palette_flow_forward,
            &state->palette_flow_wait);
        state->last_saved_filename[0] = '\0';
        state->graphic_metadata_panel_visible = 0;
        state->drawing_footer_visible = 0;
        state->drawing_hud_visible = 0;
        fractus_app_seed_zoom_history(
            &state->zoom_history,
            state->view,
            &state->mandelbrot_params,
            &state->mandelbrot_dem_params,
            &state->julia_params,
            &state->julia_dem_params,
            &state->biomorph_params);
        if (state->view == FRACTUS_APP_VIEW_MANDELBROT) {
            state->mandelbrot_needs_render = 1;
        } else if (state->view == FRACTUS_APP_VIEW_MANDELBROT_DEM) {
            state->mandelbrot_dem_needs_render = 1;
        } else if (state->view == FRACTUS_APP_VIEW_JULIA) {
            state->julia_needs_render = 1;
        } else if (state->view == FRACTUS_APP_VIEW_JULIA_DEM) {
            state->julia_dem_needs_render = 1;
        } else if (state->view == FRACTUS_APP_VIEW_BIOMORPH) {
            state->biomorph_needs_render = 1;
        } else if (state->view == FRACTUS_APP_VIEW_PLASMA_RECTANGULAR) {
            state->plasma_rectangular_needs_render = 1;
        } else if (state->view == FRACTUS_APP_VIEW_PLASMA_FRACTINT) {
            state->plasma_fractint_needs_render = 1;
        } else if (state->view == FRACTUS_APP_VIEW_PLASMA_CIRCULAR) {
            state->plasma_circular_needs_render = 1;
        } else if (fractus_app_view_uses_projection(state->view)) {
            state->attractor_needs_render = 1;
            state->duffing_phase = state->duffing_params.phase_deg;
            state->flow_camera = *fractus_active_flow(state);
            if (state->view == FRACTUS_APP_VIEW_CURVE && state->curves.model == FRACTUS_CURVE_HILBERT_3D) {
                const fractus_curve_params *p = &state->curves.draft;
                state->flow_camera.projection = p->projection;
                state->flow_camera.rot_x = p->angles[0];
                state->flow_camera.rot_y = p->angles[1];
                state->flow_camera.rot_z = p->angles[2];
            }
            if (state->view == FRACTUS_APP_VIEW_MOUNTAINS || state->view == FRACTUS_APP_VIEW_HONDA) {
                const double *a = state->view == FRACTUS_APP_VIEW_HONDA ?
                    state->honda.draft.rotation : state->mountains.saved.angles;
                state->flow_camera.projection = state->view == FRACTUS_APP_VIEW_HONDA ?
                    state->honda.draft.projection : state->mountains.saved.projection;
                state->flow_camera.rot_x = a[0];
                state->flow_camera.rot_y = a[1];
                state->flow_camera.rot_z = a[2];
            }
            state->flow_dragging = 0;
            state->attractor_panning = 0;
            state->attractor_visible = state->view == FRACTUS_APP_VIEW_NEWTON ? state->newton.saved[state->newton.model].window :
                state->view == FRACTUS_APP_VIEW_FERN ? state->ferns.draft.window :
                state->view == FRACTUS_APP_VIEW_HONDA ? state->honda.draft.window :
                state->view == FRACTUS_APP_VIEW_MOUNTAINS ? state->mountains.saved.window :
                state->view == FRACTUS_APP_VIEW_CURVE ? state->curves.draft.window :
                state->view == FRACTUS_APP_VIEW_ATTRACTOR_2D
                ? fractus_active_map(state)->window
                : state->flow_camera.window;
            fractus_app_zoom_history_clear(&state->zoom_history);
            state->zone_selection.active = 0;
            state->zone_selection.has_first_corner = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_GRAPHIC && previous_view != FRACTUS_APP_VIEW_GRAPHIC) {
        state->drawing_presented_once = 1;
        state->has_render_time = 0;
        fractus_app_clear_palette_flow(
            &state->palette_flow_active,
            &state->palette_flow_rate,
            &state->palette_flow_forward,
            &state->palette_flow_wait);
        state->last_saved_filename[0] = '\0';
        state->graphic_metadata_panel_visible = 0;
        state->drawing_footer_visible = 0;
        state->drawing_hud_visible = 0;
    }
}

void fractus_app_dispatch(fractus_app_state *state)
{
    fractus_app_view previous_view = state->view;

    /* Palette cycling and static drawings always use the unshaded palette. */
    if (state->trail_palette_saved) {
        state->core.drawing_framebuffer.palette = state->trail_palette;
        state->core.drawing_framebuffer.palette_dirty = 1;
        state->trail_palette_saved = 0;
    }

    if ((fractus_app_view_is_generated_drawing(state->view) || state->view == FRACTUS_APP_VIEW_GRAPHIC) &&
        state->palette_flow_active) {
        fractus_app_step_palette_flow(
            &state->core.drawing_framebuffer,
            state->palette_flow_rate,
            state->palette_flow_forward,
            &state->palette_flow_wait);
    }

    if (state->view == FRACTUS_APP_VIEW_MAIN_MENU) {
        if (fractus_app_run_main_menu_view(
                &state->platform,
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                &state->view,
                &state->running,
                &state->config,
                &state->config_draft,
                &state->mandelbrot_params,
                &state->mandelbrot_dem_params,
                &state->julia_params,
                &state->julia_dem_params,
                &state->biomorph_params,
                &state->biomorph_pending,
                &state->plasma_rectangular_params,
                &state->plasma_circular_params,
                &state->plasma_fractint_params,
                &state->lorenz_params,
                &state->attractor_selected_method,
                &state->biomorph_fields,
                &state->iterations_field,
                &state->escape_radius_field,
                &state->biomorph_iterations_field,
                &state->biomorph_radius_field,
                &state->biomorph_cutoff_field,
                &state->plasma_rect_seed_field,
                &state->plasma_fractint_seed_field,
                &state->plasma_fractint_grain_field,
                &state->plasma_circ_seed_field,
                &state->plasma_rect_dispersion_field,
                &state->plasma_circ_count_field,
                &state->plasma_circ_radius_field,
                state->graphic_files,
                &state->graphic_file_count,
                &state->graphic_file_page,
                state->palette_files,
                &state->palette_file_count,
                &state->palette_file_page,
                state->runtime_error_message,
                sizeof(state->runtime_error_message),
                state->cfg_path,
                &state->save_next_graphic) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: main menu failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_MANDELBROT_MENU) {
        if (fractus_app_run_mandelbrot_menu_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->mandelbrot_params,
                &state->mandelbrot_pending,
                &state->mandelbrot_fields,
                &state->mandelbrot_dem_params,
                &state->mandelbrot_dem_pending,
                &state->mandelbrot_dem_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: mandelbrot menu failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_MANDELBROT_CONFIG) {
        if (fractus_app_run_mandelbrot_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->mandelbrot_params,
                &state->mandelbrot_pending,
                &state->mandelbrot_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: mandelbrot config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_MANDELBROT_DEM_CONFIG) {
        if (fractus_app_run_mandelbrot_dem_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->mandelbrot_dem_params,
                &state->mandelbrot_dem_pending,
                &state->mandelbrot_dem_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: mandelbrot dem config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_JULIA_MENU) {
        if (fractus_app_run_julia_menu_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->julia_params,
                &state->julia_pending,
                &state->julia_fields,
                &state->julia_dem_params,
                &state->julia_dem_pending,
                &state->julia_dem_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: julia menu failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_JULIA_CONFIG) {
        if (fractus_app_run_julia_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->julia_params,
                &state->julia_pending,
                &state->julia_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: julia config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_JULIA_DEM_CONFIG) {
        if (fractus_app_run_julia_dem_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->julia_dem_params,
                &state->julia_dem_pending,
                &state->julia_dem_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: julia dem config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_BIOMORPH_CONFIG) {
        if (fractus_app_run_biomorph_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->biomorph_params,
                &state->biomorph_pending,
                &state->biomorph_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: biomorph config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PLASMA_MENU) {
        if (fractus_app_run_plasma_menu_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->plasma_rectangular_params,
                &state->plasma_rectangular_pending,
                &state->plasma_fractint_params,
                &state->plasma_fractint_pending,
                &state->plasma_circular_params,
                &state->plasma_circular_pending,
                &state->plasma_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: plasma menu failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PLASMA_RECTANGULAR_CONFIG) {
        if (fractus_app_run_plasma_rectangular_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->plasma_rectangular_params,
                &state->plasma_rectangular_pending,
                &state->plasma_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: plasma rectangular config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PLASMA_FRACTINT_CONFIG) {
        if (fractus_app_run_plasma_fractint_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->plasma_fractint_params,
                &state->plasma_fractint_pending,
                &state->plasma_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: plasma fractint config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PLASMA_CIRCULAR_CONFIG) {
        if (fractus_app_run_plasma_circular_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->plasma_circular_params,
                &state->plasma_circular_pending,
                &state->plasma_fields,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: plasma circular config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_NEWTON_MENU || state->view == FRACTUS_APP_VIEW_NEWTON_CONFIG) {
        fractus_size_u32 drawing_size;
        int fullscreen;
        if (fractus_app_resolve_drawing_video_mode(&state->config, &drawing_size, &fullscreen) != FRACTUS_STATUS_OK ||
            fractus_app_newton(&state->newton, &state->core.ui_framebuffer, &state->fonts,
                &state->ui, &state->view, drawing_size) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: Newton dialog failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_FERN_MENU || state->view == FRACTUS_APP_VIEW_FERN_CONFIG) {
        if (fractus_app_ferns(&state->ferns, &state->core.ui_framebuffer, &state->fonts,
                &state->ui, &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: fern dialog failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_HONDA_MENU || state->view == FRACTUS_APP_VIEW_HONDA_CONFIG) {
        if (fractus_app_honda(&state->honda, &state->core.ui_framebuffer, &state->fonts,
                &state->ui, &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: Honda dialog failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_MOUNTAIN_CONFIG) {
        if (fractus_app_mountains(&state->mountains, &state->core.ui_framebuffer, &state->fonts,
                &state->ui, &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: mountain dialog failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_CURVES_MENU || state->view == FRACTUS_APP_VIEW_CURVES_CONFIG) {
        if (fractus_app_curves(&state->curves, &state->core.ui_framebuffer, &state->fonts,
                &state->ui, &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: curve dialog failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU ||
               state->view == FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU) {
        if (fractus_app_run_attractors_menu_view(
                &state->dadras_params,
                &state->chen_params,
                &state->rossler_params,
                &state->aizawa_params,
                &state->duffing_3d_params,
                &state->chua_params,
                &state->sprott_f_params,
                &state->halvorsen_params,
                &state->thomas_params,
                &state->ikeda_params,
                &state->gumowski_params,
                &state->dejong_params,
                &state->lozi_params,
                &state->duffing_params,
                &state->field_golubitsky_params,
                &state->svensson_params,
                &state->pickover_params,
                &state->tinkerbell_params,
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->lorenz_params,
                &state->flow_pending,
                &state->henon_params,
                &state->attractor_fields,
                &state->attractor_selected_method,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: attractors menu failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_ATTRACTORS_CONFIG) {
        if (fractus_app_run_attractors_config_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                fractus_active_flow(state),
                &state->flow_pending,
                fractus_active_map(state),
                &state->attractor_fields,
                &state->attractor_selected_method,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: attractors config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_VIDEO_CONFIG) {
        if (fractus_app_run_video_config_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                &state->config,
                &state->config_draft,
                &state->mandelbrot_params,
                &state->julia_params,
                &state->biomorph_params,
                state->cfg_path,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: video config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_GRAPHIC_FORMAT_CONFIG) {
        if (fractus_app_run_graphic_format_config_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                &state->config,
                &state->config_draft,
                state->cfg_path,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: graphic format config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_FRACTALS_DEFAULT_CONFIG) {
        if (fractus_app_run_fractals_default_config_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                &state->config,
                &state->config_draft,
                &state->mandelbrot_params,
                &state->mandelbrot_dem_params,
                &state->julia_params,
                &state->julia_dem_params,
                &state->biomorph_params,
                &state->plasma_rectangular_params,
                &state->plasma_circular_params,
                &state->plasma_fractint_params,
                state->cfg_path,
                &state->iterations_field,
                &state->escape_radius_field,
                &state->biomorph_iterations_field,
                &state->biomorph_radius_field,
                &state->biomorph_cutoff_field,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: fractals default config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_FRACTALS_ANIMATION_CONFIG ||
               state->view == FRACTUS_APP_VIEW_JULIA_ANIMATION) {
        if (fractus_app_animation_config(state) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: animation settings failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_FRACTALS_PLASMA_CONFIG) {
        if (fractus_app_run_fractals_plasma_config_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                &state->config,
                &state->config_draft,
                &state->mandelbrot_params,
                &state->mandelbrot_dem_params,
                &state->julia_params,
                &state->julia_dem_params,
                &state->biomorph_params,
                &state->plasma_rectangular_params,
                &state->plasma_circular_params,
                &state->plasma_fractint_params,
                state->cfg_path,
                &state->plasma_rect_seed_field,
                &state->plasma_rect_dispersion_field,
                &state->plasma_fractint_seed_field,
                &state->plasma_fractint_grain_field,
                &state->plasma_circ_seed_field,
                &state->plasma_circ_count_field,
                &state->plasma_circ_radius_field,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: fractals plasma config failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_LOAD_GRAPHIC) {
        if (fractus_app_ensure_drawing_framebuffer_size(&state->config, &state->core.drawing_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: drawing framebuffer resize failed");
            state->running = 0;
        } else if (fractus_app_run_load_graphic_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                state->graphic_files,
                state->graphic_file_count,
                &state->graphic_file_page,
                &state->config,
                state->cfg_path,
                &state->loaded_graphic_metadata,
                &state->has_loaded_graphic_metadata,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: graphic load failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_LOAD_PALETTE) {
        if (fractus_app_run_load_palette_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                state->palette_files,
                state->palette_file_count,
                &state->palette_file_page,
                &state->config,
                state->cfg_path,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: palette load failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_LOAD_GRAPHIC_PALETTE) {
        if (fractus_app_run_load_graphic_palette_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                state->graphic_files,
                state->graphic_file_count,
                &state->graphic_file_page,
                &state->config,
                state->cfg_path,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: graphic palette load failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_CHANGE_GRAPHIC_PALETTE_GRAPHIC) {
        if (fractus_app_ensure_drawing_framebuffer_size(&state->config, &state->core.drawing_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: drawing framebuffer resize failed");
            state->running = 0;
        } else if (fractus_app_run_change_graphic_palette_graphic_view(
                &state->platform,
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                state->graphic_files,
                state->graphic_file_count,
                &state->graphic_file_page,
                state->palette_files,
                &state->palette_file_count,
                &state->palette_file_page,
                state->selected_graphic_path,
                sizeof(state->selected_graphic_path),
                &state->config,
                state->cfg_path,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: change graphic palette graphic failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_CHANGE_GRAPHIC_PALETTE_PALETTE) {
        if (fractus_app_run_change_graphic_palette_palette_view(
                &state->platform,
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                state->palette_files,
                state->palette_file_count,
                &state->palette_file_page,
                state->selected_graphic_path,
                &state->config,
                state->cfg_path,
                state->runtime_error_message,
                sizeof(state->runtime_error_message),
                &state->loaded_graphic_metadata,
                &state->has_loaded_graphic_metadata,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: change graphic palette palette failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PALETTE_EDIT_SELECT) {
        if (fractus_app_run_palette_edit_select_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                &state->palette_selected_index,
                &state->palette_original_color,
                &state->palette_pending_color,
                &state->palette_red_field,
                &state->palette_green_field,
                &state->palette_blue_field,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: palette edit selection failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PALETTE_EDIT_COLOR) {
        if (fractus_app_run_palette_edit_color_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                state->cfg_path,
                &state->config,
                state->palette_selected_index,
                state->palette_original_color,
                &state->palette_pending_color,
                &state->palette_red_field,
                &state->palette_green_field,
                &state->palette_blue_field,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: palette color editor failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PALETTE_COPY_SOURCE) {
        if (fractus_app_run_palette_copy_source_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                &state->palette_copy_color,
                &state->palette_copy_source_index,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: palette copy source failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PALETTE_COPY_TARGETS) {
        if (fractus_app_run_palette_copy_targets_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                state->cfg_path,
                &state->config,
                state->palette_copy_source_index,
                state->palette_copy_color,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: palette copy target failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PALETTE_GRADIENT_FIRST) {
        if (fractus_app_run_palette_gradient_first_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                &state->palette_gradient_first_index,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: palette gradient first failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_PALETTE_GRADIENT_SECOND) {
        if (fractus_app_run_palette_gradient_second_view(
                &state->core.ui_framebuffer,
                &state->core.drawing_framebuffer,
                &state->fonts,
                &state->ui,
                state->cfg_path,
                &state->config,
                state->palette_gradient_first_index,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: palette gradient second failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_ERROR) {
        if (fractus_app_run_error_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                state->runtime_error_message,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: error dialog failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_CONFIG_FORMAT_NOTICE) {
        if (fractus_app_run_config_format_notice_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: config format notice failed");
            state->running = 0;
        }
    } else if (state->view == FRACTUS_APP_VIEW_ABOUT) {
        if (fractus_app_run_about_view(
                &state->core.ui_framebuffer,
                &state->fonts,
                &state->ui,
                &state->view) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: about dialog failed");
            state->running = 0;
        }
    } else {
        fractus_app_dispatch_drawing(state);
    }
    fractus_app_transition(state, previous_view);
}
