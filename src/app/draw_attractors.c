#include "app/display.h"
#include "app/dispatch.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "app/navigation.h"
#include "app/dialogs.h"
#include "app/palette_flow.h"
#include "app/render.h"
#include "app/hud.h"
#include "app/zoom.h"

#include "core/plane.h"

/* Defer the menu action until release so a drag can use the same button. */
int fractus_app_projection_right_click(fractus_app_state *state)
{
    const fractus_ui_context *ui = &state->ui;
    const fractus_framebuffer *fb = &state->core.drawing_framebuffer;
    if (state->zone_selection.active || state->flow_dragging || !state->zoom_history.count ||
        ui->wheel_delta || ui->key_press_pending) {
        state->attractor_panning = 0;
        return 0;
    }
    if (fractus_app_pan_start(&state->platform, fb, ui, &state->attractor_pan_start)) {
        state->attractor_panning = 1;
        state->attractor_pan_moved = 0;
        state->attractor_pan_end = state->attractor_pan_start;
    }
    if (!state->attractor_panning) return 0;

    fractus_point_i32 start = state->attractor_pan_start;
    fractus_app_pan_position(&state->platform, fb, ui, &state->attractor_pan_end);
    fractus_point_i32 end = state->attractor_pan_end;
    if (start.x != end.x || start.y != end.y) state->attractor_pan_moved = 1;
    if (!fractus_app_pan_finished(ui)) return 0;

    state->attractor_panning = 0;
    if (!state->attractor_pan_moved)
        return ui->release_pending && ui->release_event.buttons.right;

    fractus_attractor_window next = state->attractor_visible;
    if (fractus_plane_pan(&next.xmin, &next.xmax, &next.ymin, &next.ymax,
            fb->size.width, fb->size.height, start.x, start.y, end.x, end.y) &&
        fractus_attractor_window_valid(&next) &&
        fractus_app_zoom_history_push(&state->zoom_history, next.xmin, next.xmax, next.ymin, next.ymax, NULL)) {
        state->attractor_visible = next;
        state->attractor_needs_render = 1;
        state->drawing_presented_once = 0;
    }
    return 0;
}

/* Translate the visible pixels while dragging. Even a trillion-point map
   only needs a new render when the user releases the button. */
static void preview_pan(fractus_framebuffer *dst, const fractus_framebuffer *src,
    fractus_point_i32 start, fractus_point_i32 end)
{
    int dx = end.x - start.x, dy = end.y - start.y;
    int w = (int)src->size.width, h = (int)src->size.height;
    memset(dst->index_pixels, 0, (size_t)dst->pitch_pixels * h);
    if (dx <= -w || dx >= w || dy <= -h || dy >= h) return;
    int left = dx > 0 ? dx : 0, right = dx < 0 ? w + dx : w;
    int top = dy > 0 ? dy : 0, bottom = dy < 0 ? h + dy : h;
    for (int y = top; y < bottom; ++y) {
        memcpy(dst->index_pixels + (size_t)y * dst->pitch_pixels + left,
            src->index_pixels + (size_t)(y - dy) * src->pitch_pixels + (left - dx), right - left);
    }
}

static int rotate_view(fractus_app_state *state, const fractus_framebuffer *fb)
{
    const fractus_ui_context *ui = &state->ui;
    if (state->zone_selection.active || !state->zoom_history.count ||
        (ui->key_press_pending && (ui->key_pressed == 's' || ui->key_pressed == 'S'))) {
        state->flow_dragging = 0;
        return 0;
    }
    fractus_point_i32 pixel;
    if (ui->press_pending && ui->press_event.buttons.left) {
        state->flow_pointer = ui->press_event.position;
        state->flow_dragging = !state->platform.initialized ||
            fractus_app_map_drawing_window_point(&state->platform, fb, state->flow_pointer, &pixel);
    }
    if (!state->flow_dragging) return 0;
    int released = ui->release_pending && ui->release_event.buttons.left;
    fractus_point_i32 pos = released ? ui->release_event.position : ui->pointer_position;
    if (released || !ui->buttons_down.left) state->flow_dragging = 0;
    double dx = (double)pos.x - state->flow_pointer.x;
    double dy = (double)pos.y - state->flow_pointer.y;
    state->flow_pointer = pos;
    if (!dx && !dy) return 0;

    fractus_attractor_3d_params *camera = &state->flow_camera;
    if (camera->projection != FRACTUS_FLOW_PROJECTION_CUSTOM) {
        /* Custom projections rotate around the sampled Z midpoint. Translate
           every zoom level into that coordinate system without changing scale. */
        if (state->view == FRACTUS_APP_VIEW_ATTRACTOR_3D && camera->projection != FRACTUS_FLOW_PROJECTION_XY) {
            double offset = state->flow_cache.z_center;
            state->attractor_visible.ymin -= offset;
            state->attractor_visible.ymax -= offset;
            for (int i = 0; i < state->zoom_history.count; ++i) {
                state->zoom_history.frames[i].ymin -= offset;
                state->zoom_history.frames[i].ymax -= offset;
            }
        }
        camera->rot_x = camera->projection == FRACTUS_FLOW_PROJECTION_XY ? 90 : 0;
        camera->rot_y = camera->projection == FRACTUS_FLOW_PROJECTION_YZ ? -90 : 0;
        camera->rot_z = 0;
        camera->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
    }
    fractus_size_u32 size = fb->size;
    if (fractus_platform_get_output_size(&state->platform, &size) != FRACTUS_STATUS_OK)
        size = fb->size;
    double sensitivity = 180.0 / fmax(1, fmin(size.width, size.height));
    camera->rot_x = remainder(camera->rot_x - dy * sensitivity, 360.0);
    camera->rot_y = remainder(camera->rot_y + dx * sensitivity, 360.0);
    return 1;
}

static int handle_attractor_zoom(fractus_app_state *state, const fractus_framebuffer *fb)
{
    fractus_attractor_window next = state->attractor_visible;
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
        if (!changed || !fractus_attractor_window_valid(&next) ||
            !fractus_app_zoom_history_push(history, next.xmin, next.xmax, next.ymin, next.ymax, NULL)) {
            return 0;
        }
    }
    state->attractor_visible = next;
    return 1;
}

void fractus_app_draw_projection(fractus_app_state *state, fractus_drawing_frame *frame)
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
            state->attractor_needs_render = 1;
        }
    }
    if (!state->running) {
        return;
    }

    fractus_framebuffer *fb = &state->core.drawing_framebuffer;
    int newton = state->view == FRACTUS_APP_VIEW_NEWTON;
    fractus_newton_params polynomial = state->newton.saved[state->newton.model];
    int fern = state->view == FRACTUS_APP_VIEW_FERN;
    fractus_fern_params plant = state->ferns.draft;
    int honda = state->view == FRACTUS_APP_VIEW_HONDA;
    fractus_honda_params tree = state->honda.draft;
    int spatial_tree = honda && tree.model >= HONDA_MONOPODIAL;
    int mountains = state->view == FRACTUS_APP_VIEW_MOUNTAINS;
    int spatial_terrain = mountains && state->mountains.saved.mode != FRACTUS_TERRAIN_MAP;
    int was_dragging = state->flow_dragging;
    int is_curve = state->view == FRACTUS_APP_VIEW_CURVE;
    int is_flow = state->view == FRACTUS_APP_VIEW_ATTRACTOR_3D;
    int is_map = state->view == FRACTUS_APP_VIEW_ATTRACTOR_2D;
    int spatial_curve = is_curve && state->curves.model == FRACTUS_CURVE_HILBERT_3D;
    if (!state->attractor_panning && (((is_flow || spatial_tree || spatial_curve || spatial_terrain) && rotate_view(state, fb)) || handle_attractor_zoom(state, fb))) {
        state->attractor_needs_render = 1;
        state->drawing_presented_once = 0;
        state->save_next_graphic = 0;
        frame->render_save_next_graphic = 0;
        frame->save_requested_this_frame = 0;
        state->drawing_footer_visible = 0;
        state->graphic_metadata_panel_visible = 0;
    }
    if (spatial_terrain && was_dragging && (!state->flow_dragging || frame->render_save_next_graphic))
        state->attractor_needs_render = 1;
    if (honda && state->honda.growing) {
        fractus_honda_dialog *d = &state->honda;
        uint64_t now = fractus_platform_get_ticks_ms(&state->platform);
        uint64_t elapsed = now - d->last_growth_ms;
        if (state->attractor_panning || state->zone_selection.active || frame->render_save_next_graphic) {
            d->last_growth_ms = now;
        } else if (elapsed >= 16) {
            d->last_growth_ms = now;
            if (d->cycling_seasons) {
                double previous = tree.season_phase;
                tree.season_phase = d->draft.season_phase = fmod(previous + elapsed / 4000.0, 4.0);
                if (tree.leaves && fractus_honda_foliage_changed(previous,tree.season_phase))
                    state->attractor_needs_render = 1;
                if (!state->attractor_needs_render)
                    fractus_honda_update_seasons(fb,tree.leaves,tree.season_phase);
            } else {
                tree.growth = d->draft.growth = fmin(1,tree.growth + elapsed / 8000.0);
                d->cycling_seasons = tree.growth >= 1 && tree.palette == HONDA_SEASONS;
                d->growing = tree.growth < 1 || d->cycling_seasons;
                state->attractor_needs_render = 1;
            }
        }
    }
    if (spatial_tree) {
        tree.projection = state->flow_camera.projection;
        tree.rotation[0] = state->flow_camera.rot_x;
        tree.rotation[1] = state->flow_camera.rot_y;
        tree.rotation[2] = state->flow_camera.rot_z;
    }
    fractus_mountain_params terrain = state->mountains.saved;
    if (mountains) {
        terrain.projection = spatial_terrain ? state->flow_camera.projection : FRACTUS_FLOW_PROJECTION_XY;
        terrain.angles[0] = state->flow_camera.rot_x;
        terrain.angles[1] = state->flow_camera.rot_y;
        terrain.angles[2] = state->flow_camera.rot_z;
    }
    fractus_attractor_2d_params current = is_map ? *fractus_active_map(state) : (fractus_attractor_2d_params){0};
    fractus_curve_params curve = state->curves.draft;
    if (spatial_curve) {
        curve.projection = state->flow_camera.projection;
        curve.angles[0] = state->flow_camera.rot_x;
        curve.angles[1] = state->flow_camera.rot_y;
        curve.angles[2] = state->flow_camera.rot_z;
    }
    const fractus_curve_drawing *drawing = is_curve ? &fractus_curve_drawings[state->curves.model] : NULL;
    int duffing = is_map && current.kind == FRACTUS_MAP_DUFFING;
    if (duffing) {
        uint64_t now = fractus_platform_get_ticks_ms(&state->platform);
        if (state->phase_animating && !state->attractor_panning && !state->zone_selection.active &&
            !frame->render_save_next_graphic && now - state->phase_last_ms >= 50) {
            state->phase_last_ms = now;
            state->duffing_phase = fmod(state->duffing_phase + 360.0 / 64, 360.0);
            state->attractor_needs_render = 1;
        }
        current.phase_deg = state->duffing_phase;
    }
    fractus_attractor_3d_params flow = state->flow_camera;
    polynomial.window = plant.window = tree.window = terrain.window = curve.window = current.window = flow.window = state->attractor_visible;

    if (is_flow && state->flow_animating && state->flow_cache.samples) {
        state->trail_palette = fb->palette;
        if (fractus_flow_draw_trail(fb, &flow, &state->flow_cache,
                fractus_platform_get_ticks_ms(&state->platform))) {
            state->trail_palette_saved = 1;
            state->attractor_needs_render = 0;
            state->has_render_time = 0;
        } else {
            state->flow_animating = 0;
            state->attractor_needs_render = 1;
        }
    }
    int new_background = state->attractor_needs_render;
    if (state->attractor_needs_render) {
        state->render_started_ms = fractus_platform_get_ticks_ms(&state->platform);
        fractus_app_render_feedback feedback;
        fractus_render_progress progress;
        fractus_app_begin_render_feedback(&feedback, &progress, &state->platform, &state->config,
            fb, &state->zone_overlay_framebuffer, &state->fonts, state->render_started_ms);
        feedback.blank_background = 1;
        fractus_status status = newton
            ? fractus_render_newton(fb,&polynomial,&progress)
            : fern
            ? fractus_render_fern(fb,&plant,&progress,&state->attractor_visible)
            : honda
            ? fractus_render_honda(fb,&tree,&state->honda.cache,&progress,&state->attractor_visible)
            : mountains
            ? fractus_render_mountains(fb, &terrain, &state->mountains.terrain,
                state->flow_dragging && !frame->render_save_next_graphic, &progress, &state->attractor_visible)
            : is_curve
            ? drawing->render(fb, &curve, &progress, &state->attractor_visible)
            : duffing
            ? fractus_duffing_render(fb, &current, &progress, &state->attractor_visible, &state->duffing_cache)
            : is_map
            ? fractus_fractal_render_map_progress(fb, &current, &progress, &state->attractor_visible)
            : fractus_flow_render_cached(fb, &flow, &state->attractor_visible, &state->flow_cache);
        if (status == FRACTUS_STATUS_INVALID_ARGUMENT) {
            /* The orbit may diverge after the initial validation sample. */
            if (newton) state->newton.error = 1;
            else if (fern) state->ferns.error = 1;
            else if (honda) state->honda.error = 1;
            else if (mountains) state->mountains.error = 1;
            else if (is_curve) state->curves.panel.error = 1;
            else if (is_map) state->attractor_fields.map_error = 1;
            else state->attractor_fields.panel.error = 2;
            status = FRACTUS_STATUS_CANCELLED;
        }
        if (!fractus_app_finish_render(status, &feedback,
                newton ? FRACTUS_APP_VIEW_NEWTON_CONFIG :
                fern ? FRACTUS_APP_VIEW_FERN_CONFIG :
                honda ? FRACTUS_APP_VIEW_HONDA_CONFIG :
                mountains ? FRACTUS_APP_VIEW_MOUNTAIN_CONFIG :
                is_curve ? FRACTUS_APP_VIEW_CURVES_CONFIG : FRACTUS_APP_VIEW_ATTRACTORS_CONFIG,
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
    polynomial.window = plant.window = tree.window = terrain.window = curve.window = current.window = flow.window = state->attractor_visible;
    if (is_map && state->map_animating) {
        state->trail_palette = fb->palette;
        if (fractus_map_draw_trail(fb, &current, &state->map_trail,
                fractus_platform_get_ticks_ms(&state->platform), new_background)) {
            state->trail_palette_saved = 1;
        } else {
            fractus_map_stop_trail(fb, &state->map_trail);
            state->map_animating = 0;
            fractus_app_log("runtime: map trail unavailable");
        }
    }
    if (!state->zoom_history.count) {
        fractus_app_zoom_history_reset(&state->zoom_history, current.window.xmin, current.window.xmax,
            current.window.ymin, current.window.ymax, NULL);
    }
    fractus_graphic_metadata metadata = newton
        ? (fractus_graphic_metadata){.kind = FRACTUS_GRAPHIC_KIND_NEWTON, .width = fb->size.width,
            .height = fb->size.height, .params.newton = polynomial}
        : fern
        ? (fractus_graphic_metadata){.kind = FRACTUS_GRAPHIC_KIND_FERN, .width = fb->size.width,
            .height = fb->size.height, .params.fern = plant}
        : honda
        ? (fractus_graphic_metadata){.kind = FRACTUS_GRAPHIC_KIND_HONDA, .width = fb->size.width,
            .height = fb->size.height, .params.honda = tree}
        : mountains
        ? (fractus_graphic_metadata){.kind = FRACTUS_GRAPHIC_KIND_MOUNTAINS, .width = fb->size.width,
            .height = fb->size.height, .params.mountains = terrain}
        : is_curve
        ? (fractus_graphic_metadata){.kind = drawing->kind, .width = fb->size.width,
            .height = fb->size.height, .params.curve = curve}
        : is_map
        ? fractus_graphic_metadata_from_map(&current, fb->size.width, fb->size.height)
        : fractus_graphic_metadata_from_flow(&flow, fb->size.width, fb->size.height);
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
    int preview = state->attractor_panning && state->attractor_pan_moved;
    if (preview || state->drawing_footer_visible || state->graphic_metadata_panel_visible || state->zone_selection.active) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, &state->core.drawing_framebuffer) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: attractor overlay copy failed");
            state->running = 0;
        } else {
            if (preview) preview_pan(&state->zone_overlay_framebuffer, fb,
                state->attractor_pan_start, state->attractor_pan_end);
            if (state->drawing_footer_visible) {
                (void)fractus_app_draw_drawing_footer_ex(
                    &state->zone_overlay_framebuffer,
                    &state->fonts,
                    spatial_tree ? "ESC: menú - A: animar/pausar - Izq: girar - Der: desplazar - S: zona - rueda: zoom - X/Z: historial\nG: grabar - M: metadatos - F/Del: flujo paleta - +/-: velocidad - I: información"
                    : honda ? "ESC: menú - A: animar/pausar - Der: desplazar - S: zona - rueda: zoom - X/Z: historial\nG: grabar - M: metadatos - F/Del: flujo paleta - +/-: velocidad - I: información"
                    : spatial_curve || spatial_terrain ? "ESC: menú - Izq: girar - Der: desplazar - S: zona - rueda: zoom - X/Z: historial\nG: grabar - M: metadatos - F/Del: flujo paleta - +/-: velocidad - I: información"
                    : newton || fern || is_curve || mountains ? "ESC: menú - Arrastre derecho: desplazar - S: zona - rueda: zoom - X/Z: historial\nG: grabar - M: metadatos - F/Del: flujo paleta - +/-: velocidad - I: información"
                    : duffing && !current.continuous ?
                    "ESC: menú - A: estela - P: animar/pausar fase - Der: desplazar - S: zona - rueda: zoom - X/Z: historial\nG: grabar - M: metadatos - F/Del: flujo paleta - +/-: velocidad - I: información"
                    : is_map ? "ESC: menú - A: estela - Arrastre derecho: desplazar - S: zona - rueda: zoom - X/Z: historial\nG: grabar - M: metadatos - F/Del: flujo paleta - +/-: velocidad - I: información"
                    : "ESC: menú - A: estela - Izq: girar - Der: desplazar - S: zona - rueda: zoom - X/Z: historial\nG: grabar - M: metadatos - F/Del: flujo paleta - +/-: velocidad - I: información",
                    state->last_saved_filename,
                    1);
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
