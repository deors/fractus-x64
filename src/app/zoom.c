#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "app/fractal.h"

#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "app/zoom.h"

static const fractus_hp_window *fractus_app_plane_window_const(
    fractus_app_view view,
    const fractus_mandelbrot_params *mandelbrot,
    const fractus_mandelbrot_dem_params *mandelbrot_dem,
    const fractus_julia_params *julia,
    const fractus_julia_dem_params *julia_dem,
    const fractus_biomorph_params *biomorph)
{
    if (view == FRACTUS_APP_VIEW_MANDELBROT && mandelbrot != NULL) {
        return &mandelbrot->precise;
    }
    if (view == FRACTUS_APP_VIEW_MANDELBROT_DEM && mandelbrot_dem != NULL) {
        return &mandelbrot_dem->precise;
    }
    if (view == FRACTUS_APP_VIEW_JULIA && julia != NULL) {
        return &julia->precise;
    }
    if (view == FRACTUS_APP_VIEW_JULIA_DEM && julia_dem != NULL) {
        return &julia_dem->precise;
    }
    if (view == FRACTUS_APP_VIEW_BIOMORPH && biomorph != NULL) {
        return &biomorph->precise;
    }
    return NULL;
}

static fractus_hp_window *fractus_app_plane_window(
    fractus_app_view view,
    fractus_mandelbrot_params *mandelbrot,
    fractus_mandelbrot_dem_params *mandelbrot_dem,
    fractus_julia_params *julia,
    fractus_julia_dem_params *julia_dem,
    fractus_biomorph_params *biomorph)
{
    if (view == FRACTUS_APP_VIEW_MANDELBROT && mandelbrot != NULL) {
        return &mandelbrot->precise;
    }
    if (view == FRACTUS_APP_VIEW_MANDELBROT_DEM && mandelbrot_dem != NULL) {
        return &mandelbrot_dem->precise;
    }
    if (view == FRACTUS_APP_VIEW_JULIA && julia != NULL) {
        return &julia->precise;
    }
    if (view == FRACTUS_APP_VIEW_JULIA_DEM && julia_dem != NULL) {
        return &julia_dem->precise;
    }
    if (view == FRACTUS_APP_VIEW_BIOMORPH && biomorph != NULL) {
        return &biomorph->precise;
    }
    return NULL;
}

void fractus_app_seed_zoom_history(
    fractus_app_zoom_history *history,
    fractus_app_view view,
    const fractus_mandelbrot_params *mandelbrot,
    const fractus_mandelbrot_dem_params *mandelbrot_dem,
    const fractus_julia_params *julia,
    const fractus_julia_dem_params *julia_dem,
    const fractus_biomorph_params *biomorph)
{
    double xmin = 0.0;
    double xmax = 0.0;
    double ymin = 0.0;
    double ymax = 0.0;
    int have_bounds = 0;

    if (history == NULL) {
        return;
    }

    if (view == FRACTUS_APP_VIEW_MANDELBROT && mandelbrot != NULL) {
        xmin = mandelbrot->xmin;
        xmax = mandelbrot->xmax;
        ymin = mandelbrot->ymin;
        ymax = mandelbrot->ymax;
        have_bounds = 1;
    } else if (view == FRACTUS_APP_VIEW_MANDELBROT_DEM && mandelbrot_dem != NULL) {
        xmin = mandelbrot_dem->xmin;
        xmax = mandelbrot_dem->xmax;
        ymin = mandelbrot_dem->ymin;
        ymax = mandelbrot_dem->ymax;
        have_bounds = 1;
    } else if (view == FRACTUS_APP_VIEW_JULIA && julia != NULL) {
        xmin = julia->xmin;
        xmax = julia->xmax;
        ymin = julia->ymin;
        ymax = julia->ymax;
        have_bounds = 1;
    } else if (view == FRACTUS_APP_VIEW_JULIA_DEM && julia_dem != NULL) {
        xmin = julia_dem->xmin;
        xmax = julia_dem->xmax;
        ymin = julia_dem->ymin;
        ymax = julia_dem->ymax;
        have_bounds = 1;
    } else if (view == FRACTUS_APP_VIEW_BIOMORPH && biomorph != NULL) {
        xmin = biomorph->xmin;
        xmax = biomorph->xmax;
        ymin = biomorph->ymin;
        ymax = biomorph->ymax;
        have_bounds = 1;
    }

    if (!have_bounds) {
        return;
    }

    {
        const fractus_hp_window *stored = fractus_app_plane_window_const(
            view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph);
        fractus_hp_window current = {0};
        if (stored != NULL) {
            current = *stored;
        }
        fractus_hp_window_adopt_doubles(&current, xmin, xmax, ymin, ymax);
        if (history->view == view &&
            history->count > 0 &&
            history->cursor >= 0 &&
            history->cursor < history->count &&
            fractus_hp_window_equal(&history->frames[history->cursor].precise, &current)) {
            return;
        }

        fractus_app_zoom_history_reset(history, xmin, xmax, ymin, ymax, &current);
        history->view = view;
    }
}

int fractus_app_recall_zoom_history(
    fractus_app_zoom_history *history,
    int forward,
    fractus_app_view view,
    fractus_mandelbrot_params *mandelbrot,
    fractus_mandelbrot_dem_params *mandelbrot_dem,
    fractus_julia_params *julia,
    fractus_julia_dem_params *julia_dem,
    fractus_biomorph_params *biomorph,
    int *mandelbrot_needs_render,
    int *mandelbrot_dem_needs_render,
    int *julia_needs_render,
    int *julia_dem_needs_render,
    int *biomorph_needs_render)
{
    double xmin;
    double xmax;
    double ymin;
    double ymax;
    fractus_hp_window recalled = {0};
    int moved;

    if (!fractus_app_view_supports_zone_selection(view)) {
        return 0;
    }

    moved = forward
        ? fractus_app_zoom_history_forward(history, &xmin, &xmax, &ymin, &ymax, &recalled)
        : fractus_app_zoom_history_back(history, &xmin, &xmax, &ymin, &ymax, &recalled);
    if (!moved) {
        return 0;
    }

    if (view == FRACTUS_APP_VIEW_MANDELBROT && mandelbrot != NULL) {
        mandelbrot->xmin = xmin;
        mandelbrot->xmax = xmax;
        mandelbrot->ymin = ymin;
        mandelbrot->ymax = ymax;
        mandelbrot->precise = recalled;
        if (recalled.valid) {
            fractus_hp_window_publish_doubles(
                &mandelbrot->precise, &mandelbrot->xmin, &mandelbrot->xmax, &mandelbrot->ymin, &mandelbrot->ymax);
        }
        if (mandelbrot_needs_render != NULL) {
            *mandelbrot_needs_render = 1;
        }
    } else if (view == FRACTUS_APP_VIEW_MANDELBROT_DEM && mandelbrot_dem != NULL) {
        mandelbrot_dem->xmin = xmin;
        mandelbrot_dem->xmax = xmax;
        mandelbrot_dem->ymin = ymin;
        mandelbrot_dem->ymax = ymax;
        mandelbrot_dem->precise = recalled;
        if (recalled.valid) {
            fractus_hp_window_publish_doubles(
                &mandelbrot_dem->precise,
                &mandelbrot_dem->xmin,
                &mandelbrot_dem->xmax,
                &mandelbrot_dem->ymin,
                &mandelbrot_dem->ymax);
        }
        if (mandelbrot_dem_needs_render != NULL) {
            *mandelbrot_dem_needs_render = 1;
        }
    } else if (view == FRACTUS_APP_VIEW_JULIA && julia != NULL) {
        julia->xmin = xmin;
        julia->xmax = xmax;
        julia->ymin = ymin;
        julia->ymax = ymax;
        julia->precise = recalled;
        if (recalled.valid) {
            fractus_hp_window_publish_doubles(
                &julia->precise, &julia->xmin, &julia->xmax, &julia->ymin, &julia->ymax);
        }
        if (julia_needs_render != NULL) {
            *julia_needs_render = 1;
        }
    } else if (view == FRACTUS_APP_VIEW_JULIA_DEM && julia_dem != NULL) {
        julia_dem->xmin = xmin;
        julia_dem->xmax = xmax;
        julia_dem->ymin = ymin;
        julia_dem->ymax = ymax;
        julia_dem->precise = recalled;
        if (recalled.valid) {
            fractus_hp_window_publish_doubles(
                &julia_dem->precise, &julia_dem->xmin, &julia_dem->xmax, &julia_dem->ymin, &julia_dem->ymax);
        }
        if (julia_dem_needs_render != NULL) {
            *julia_dem_needs_render = 1;
        }
    } else if (view == FRACTUS_APP_VIEW_BIOMORPH && biomorph != NULL) {
        biomorph->xmin = xmin;
        biomorph->xmax = xmax;
        biomorph->ymin = ymin;
        biomorph->ymax = ymax;
        biomorph->precise = recalled;
        if (recalled.valid) {
            fractus_hp_window_publish_doubles(
                &biomorph->precise, &biomorph->xmin, &biomorph->xmax, &biomorph->ymin, &biomorph->ymax);
        }
        if (biomorph_needs_render != NULL) {
            *biomorph_needs_render = 1;
        }
    } else {
        return 0;
    }

    return 1;
}

static int fractus_app_read_plane_bounds(
    fractus_app_view view,
    const fractus_mandelbrot_params *mandelbrot,
    const fractus_mandelbrot_dem_params *mandelbrot_dem,
    const fractus_julia_params *julia,
    const fractus_julia_dem_params *julia_dem,
    const fractus_biomorph_params *biomorph,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax)
{
    if (xmin == NULL || xmax == NULL || ymin == NULL || ymax == NULL) {
        return 0;
    }

    if (view == FRACTUS_APP_VIEW_MANDELBROT && mandelbrot != NULL) {
        *xmin = mandelbrot->xmin;
        *xmax = mandelbrot->xmax;
        *ymin = mandelbrot->ymin;
        *ymax = mandelbrot->ymax;
        return 1;
    }
    if (view == FRACTUS_APP_VIEW_MANDELBROT_DEM && mandelbrot_dem != NULL) {
        *xmin = mandelbrot_dem->xmin;
        *xmax = mandelbrot_dem->xmax;
        *ymin = mandelbrot_dem->ymin;
        *ymax = mandelbrot_dem->ymax;
        return 1;
    }
    if (view == FRACTUS_APP_VIEW_JULIA && julia != NULL) {
        *xmin = julia->xmin;
        *xmax = julia->xmax;
        *ymin = julia->ymin;
        *ymax = julia->ymax;
        return 1;
    }
    if (view == FRACTUS_APP_VIEW_JULIA_DEM && julia_dem != NULL) {
        *xmin = julia_dem->xmin;
        *xmax = julia_dem->xmax;
        *ymin = julia_dem->ymin;
        *ymax = julia_dem->ymax;
        return 1;
    }
    if (view == FRACTUS_APP_VIEW_BIOMORPH && biomorph != NULL) {
        *xmin = biomorph->xmin;
        *xmax = biomorph->xmax;
        *ymin = biomorph->ymin;
        *ymax = biomorph->ymax;
        return 1;
    }
    return 0;
}

static int fractus_app_write_plane_bounds(
    fractus_app_view view,
    fractus_mandelbrot_params *mandelbrot,
    fractus_mandelbrot_dem_params *mandelbrot_dem,
    fractus_julia_params *julia,
    fractus_julia_dem_params *julia_dem,
    fractus_biomorph_params *biomorph,
    int *mandelbrot_needs_render,
    int *mandelbrot_dem_needs_render,
    int *julia_needs_render,
    int *julia_dem_needs_render,
    int *biomorph_needs_render,
    double xmin,
    double xmax,
    double ymin,
    double ymax)
{
    fractus_hp_window *window = fractus_app_plane_window(
        view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph);
    int double_ok = (xmax > xmin && ymax > ymin);
    int precise_ok = (window != NULL && fractus_hp_window_spans_positive(window));

    if (!double_ok && !precise_ok) {
        return 0;
    }

    if (view == FRACTUS_APP_VIEW_MANDELBROT && mandelbrot != NULL) {
        mandelbrot->xmin = xmin;
        mandelbrot->xmax = xmax;
        mandelbrot->ymin = ymin;
        mandelbrot->ymax = ymax;
        if (mandelbrot_needs_render != NULL) {
            *mandelbrot_needs_render = 1;
        }
        return 1;
    }
    if (view == FRACTUS_APP_VIEW_MANDELBROT_DEM && mandelbrot_dem != NULL) {
        mandelbrot_dem->xmin = xmin;
        mandelbrot_dem->xmax = xmax;
        mandelbrot_dem->ymin = ymin;
        mandelbrot_dem->ymax = ymax;
        if (mandelbrot_dem_needs_render != NULL) {
            *mandelbrot_dem_needs_render = 1;
        }
        return 1;
    }
    if (view == FRACTUS_APP_VIEW_JULIA && julia != NULL) {
        julia->xmin = xmin;
        julia->xmax = xmax;
        julia->ymin = ymin;
        julia->ymax = ymax;
        if (julia_needs_render != NULL) {
            *julia_needs_render = 1;
        }
        return 1;
    }
    if (view == FRACTUS_APP_VIEW_JULIA_DEM && julia_dem != NULL) {
        julia_dem->xmin = xmin;
        julia_dem->xmax = xmax;
        julia_dem->ymin = ymin;
        julia_dem->ymax = ymax;
        if (julia_dem_needs_render != NULL) {
            *julia_dem_needs_render = 1;
        }
        return 1;
    }
    if (view == FRACTUS_APP_VIEW_BIOMORPH && biomorph != NULL) {
        biomorph->xmin = xmin;
        biomorph->xmax = xmax;
        biomorph->ymin = ymin;
        biomorph->ymax = ymax;
        if (biomorph_needs_render != NULL) {
            *biomorph_needs_render = 1;
        }
        return 1;
    }
    return 0;
}

void fractus_app_commit_plane_drag(
    int *drag_active,
    int *drag_moved,
    fractus_app_view drag_view,
    fractus_app_zoom_history *history,
    const fractus_mandelbrot_params *mandelbrot,
    const fractus_mandelbrot_dem_params *mandelbrot_dem,
    const fractus_julia_params *julia,
    const fractus_julia_dem_params *julia_dem,
    const fractus_biomorph_params *biomorph)
{
    double xmin;
    double xmax;
    double ymin;
    double ymax;

    if (drag_active == NULL || drag_moved == NULL || !*drag_active) {
        return;
    }

    if (*drag_moved &&
        fractus_app_read_plane_bounds(
            drag_view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph, &xmin, &xmax, &ymin, &ymax)) {
        (void)fractus_app_zoom_history_push(
            history,
            xmin,
            xmax,
            ymin,
            ymax,
            fractus_app_plane_window_const(drag_view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph));
    }
    *drag_active = 0;
    *drag_moved = 0;
}

int fractus_app_pan_start(const fractus_platform_context *platform, const fractus_framebuffer *fb,
    const fractus_ui_context *ui, fractus_point_i32 *pixel)
{
    if (!ui->press_pending || !ui->press_event.buttons.right) return 0;
    return fractus_app_map_drawing_window_point(platform, fb, ui->press_event.position, pixel);
}

int fractus_app_pan_position(const fractus_platform_context *platform, const fractus_framebuffer *fb,
    const fractus_ui_context *ui, fractus_point_i32 *pixel)
{
    fractus_point_i32 position = ui->release_pending && ui->release_event.buttons.right
        ? ui->release_event.position : ui->pointer_position;
    return fractus_app_map_drawing_window_point_unclamped(platform, fb, position, pixel);
}

int fractus_app_pan_finished(const fractus_ui_context *ui)
{
    return (ui->release_pending && ui->release_event.buttons.right) ||
        (!ui->buttons_down.right && !(ui->press_pending && ui->press_event.buttons.right));
}

int fractus_app_handle_plane_pointer(
    fractus_app_view view,
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    const fractus_ui_context *ui,
    const fractus_app_zone_selection *selection,
    int selection_cancelled,
    fractus_app_zoom_history *history,
    int *drag_active,
    int *drag_moved,
    fractus_app_view *drag_view,
    fractus_point_i32 *drag_pixel,
    fractus_mandelbrot_params *mandelbrot,
    fractus_mandelbrot_dem_params *mandelbrot_dem,
    fractus_julia_params *julia,
    fractus_julia_dem_params *julia_dem,
    fractus_biomorph_params *biomorph,
    int *mandelbrot_needs_render,
    int *mandelbrot_dem_needs_render,
    int *julia_needs_render,
    int *julia_dem_needs_render,
    int *biomorph_needs_render)
{
    int changed = 0;
    double xmin;
    double xmax;
    double ymin;
    double ymax;
    fractus_point_i32 pixel;

    if (drag_active == NULL || drag_moved == NULL || drag_view == NULL || drag_pixel == NULL || ui == NULL) {
        return 0;
    }

    if (*drag_active && view != *drag_view) {
        fractus_app_commit_plane_drag(
            drag_active, drag_moved, *drag_view, history,
            mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph);
        return 0;
    }

    if (!fractus_app_view_supports_zone_selection(view) || framebuffer == NULL || !framebuffer->initialized) {
        *drag_active = 0;
        *drag_moved = 0;
        return 0;
    }

    if (*drag_active && ui->key_press_pending && (ui->key_pressed == 's' || ui->key_pressed == 'S')) {
        int moved = *drag_moved;
        fractus_app_commit_plane_drag(
            drag_active, drag_moved, *drag_view, history,
            mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph);
        if (moved) {
            changed = 1;
        }
    }

    if (!*drag_active && !selection_cancelled && selection != NULL && !selection->active &&
        fractus_app_pan_start(platform, framebuffer, ui, drag_pixel)) {
        *drag_active = 1;
        *drag_moved = 0;
        *drag_view = view;
    }

    if (*drag_active) {
        fractus_hp_window *window = fractus_app_plane_window(
            view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph);
        if (window != NULL &&
            fractus_app_read_plane_bounds(view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph, &xmin, &xmax, &ymin, &ymax) &&
            fractus_app_pan_position(platform, framebuffer, ui, &pixel)) {
            fractus_hp_window_adopt_doubles(window, xmin, xmax, ymin, ymax);
            if (fractus_hp_plane_pan(
                    window,
                    framebuffer->size.width,
                    framebuffer->size.height,
                    drag_pixel->x,
                    drag_pixel->y,
                    pixel.x,
                    pixel.y) &&
                fractus_app_write_plane_bounds(
                    view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph,
                    mandelbrot_needs_render, mandelbrot_dem_needs_render,
                    julia_needs_render, julia_dem_needs_render, biomorph_needs_render,
                    window->xmin.hi, window->xmax.hi, window->ymin.hi, window->ymax.hi)) {
                *drag_pixel = pixel;
                *drag_moved = 1;
                changed = 1;
            }
        }
    }

    if (*drag_active && fractus_app_pan_finished(ui)) {
        fractus_app_commit_plane_drag(
            drag_active, drag_moved, *drag_view, history,
            mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph);
    }

    if ((selection == NULL || !selection->active) && ui->wheel_delta != 0 &&
        fractus_app_map_drawing_window_point(platform, framebuffer, ui->pointer_position, &pixel)) {
        fractus_hp_window *window = fractus_app_plane_window(
            view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph);
        if (window != NULL &&
            fractus_app_read_plane_bounds(view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph, &xmin, &xmax, &ymin, &ymax)) {
            fractus_hp_window_adopt_doubles(window, xmin, xmax, ymin, ymax);
            if (fractus_hp_plane_zoom_centered(
                    window,
                    framebuffer->size.width,
                    framebuffer->size.height,
                    (double)ui->wheel_delta) &&
                fractus_app_write_plane_bounds(
                    view, mandelbrot, mandelbrot_dem, julia, julia_dem, biomorph,
                    mandelbrot_needs_render, mandelbrot_dem_needs_render,
                    julia_needs_render, julia_dem_needs_render, biomorph_needs_render,
                    window->xmin.hi, window->xmax.hi, window->ymin.hi, window->ymax.hi)) {
                (void)fractus_app_zoom_history_push(history, window->xmin.hi, window->xmax.hi, window->ymin.hi, window->ymax.hi, window);
                changed = 1;
            }
        }
    }

    return changed;
}

static int fractus_app_map_drawing_window_point_ex(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    fractus_point_i32 window_point,
    int accept_outside,
    fractus_point_i32 *framebuffer_point)
{
    fractus_size_u32 output_size;
    double scale_x;
    double scale_y;
    double scale;
    int32_t destination_x;
    int32_t destination_y;
    int32_t destination_width;
    int32_t destination_height;
    int outside;

    if (platform == NULL || framebuffer == NULL || framebuffer_point == NULL ||
        !framebuffer->initialized || framebuffer->size.width == 0u || framebuffer->size.height == 0u) {
        return 0;
    }

    /* Without a window, pointer coordinates are already framebuffer pixels. */
    if (!platform->initialized) {
        output_size = framebuffer->size;
    } else if (fractus_platform_get_output_size(platform, &output_size) != FRACTUS_STATUS_OK ||
        output_size.width == 0u || output_size.height == 0u) {
        return 0;
    }

    scale_x = (double)output_size.width / (double)framebuffer->size.width;
    scale_y = (double)output_size.height / (double)framebuffer->size.height;
    scale = (scale_x < scale_y) ? scale_x : scale_y;
    if (scale <= 0.0) {
        return 0;
    }

    destination_width = (int32_t)((double)framebuffer->size.width * scale);
    destination_height = (int32_t)((double)framebuffer->size.height * scale);
    destination_x = ((int32_t)output_size.width - destination_width) / 2;
    destination_y = ((int32_t)output_size.height - destination_height) / 2;
    outside = window_point.x < destination_x ||
        window_point.y < destination_y ||
        window_point.x >= destination_x + destination_width ||
        window_point.y >= destination_y + destination_height;
    if (outside && !accept_outside) {
        return 0;
    }

    framebuffer_point->x = (int32_t)((double)(window_point.x - destination_x) / scale);
    framebuffer_point->y = (int32_t)((double)(window_point.y - destination_y) / scale);
    if (!accept_outside) {
        framebuffer_point->x = fractus_app_clamp_i32(framebuffer_point->x, 0, (int32_t)framebuffer->size.width - 1);
        framebuffer_point->y = fractus_app_clamp_i32(framebuffer_point->y, 0, (int32_t)framebuffer->size.height - 1);
    }
    return 1;
}

int fractus_app_map_drawing_window_point(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    fractus_point_i32 window_point,
    fractus_point_i32 *framebuffer_point)
{
    return fractus_app_map_drawing_window_point_ex(platform, framebuffer, window_point, 0, framebuffer_point);
}

int fractus_app_map_drawing_window_point_unclamped(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    fractus_point_i32 window_point,
    fractus_point_i32 *framebuffer_point)
{
    return fractus_app_map_drawing_window_point_ex(platform, framebuffer, window_point, 1, framebuffer_point);
}

fractus_point_i32 fractus_app_constrain_selection_aspect_ratio(
    const fractus_framebuffer *framebuffer,
    fractus_point_i32 first,
    fractus_point_i32 current)
{
    fractus_point_i32 result;
    int32_t width;
    int32_t height;
    double target_ratio;
    double dx, dy;
    double abs_dx, abs_dy;
    double sx, sy;

    if (framebuffer == NULL || !framebuffer->initialized ||
        framebuffer->size.width < 2u || framebuffer->size.height < 2u) {
        return current;
    }

    width = (int32_t)framebuffer->size.width;
    height = (int32_t)framebuffer->size.height;
    target_ratio = (double)width / (double)height;

    dx = (double)(current.x - first.x);
    dy = (double)(current.y - first.y);
    abs_dx = fabs(dx);
    abs_dy = fabs(dy);
    sx = (dx >= 0.0) ? 1.0 : -1.0;
    sy = (dy >= 0.0) ? 1.0 : -1.0;

    if (abs_dx < 1.0 && abs_dy < 1.0) {
        return first;
    }

    /* Ajustar dimensiones para mantener la relacion de aspecto fija del dibujo */
    if (abs_dx / target_ratio >= abs_dy) {
        abs_dy = floor((abs_dx / target_ratio) + 0.5);
    } else {
        abs_dx = floor((abs_dy * target_ratio) + 0.5);
    }

    result.x = first.x + (int32_t)(sx * abs_dx);
    result.y = first.y + (int32_t)(sy * abs_dy);

    /* Limitar a los margenes del framebuffer reajustando la proporcion si se hace recorte */
    if (result.x < 0) {
        result.x = 0;
        abs_dx = (double)abs(result.x - first.x);
        abs_dy = floor((abs_dx / target_ratio) + 0.5);
        result.y = first.y + (int32_t)(sy * abs_dy);
    } else if (result.x >= width) {
        result.x = width - 1;
        abs_dx = (double)abs(result.x - first.x);
        abs_dy = floor((abs_dx / target_ratio) + 0.5);
        result.y = first.y + (int32_t)(sy * abs_dy);
    }

    if (result.y < 0) {
        result.y = 0;
        abs_dy = (double)abs(result.y - first.y);
        abs_dx = floor((abs_dy * target_ratio) + 0.5);
        result.x = first.x + (int32_t)(sx * abs_dx);
    } else if (result.y >= height) {
        result.y = height - 1;
        abs_dy = (double)abs(result.y - first.y);
        abs_dx = floor((abs_dy * target_ratio) + 0.5);
        result.x = first.x + (int32_t)(sx * abs_dx);
    }

    return result;
}

fractus_status fractus_app_draw_zone_selection_overlay(
    const fractus_platform_context *platform,
    fractus_framebuffer *framebuffer,
    const fractus_ui_context *ui,
    const fractus_app_zone_selection *selection)
{
    fractus_point_i32 cursor;

    if (platform == NULL || framebuffer == NULL || ui == NULL || selection == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (!selection->active ||
        !fractus_app_map_drawing_window_point(platform, framebuffer, ui->pointer_position, &cursor)) {
        return FRACTUS_STATUS_OK;
    }

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, 0, cursor.y, (int32_t)framebuffer->size.width - 1, cursor.y, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, cursor.x, 0, cursor.x, (int32_t)framebuffer->size.height - 1, 15u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (selection->has_first_corner) {
        fractus_point_i32 constrained = fractus_app_constrain_selection_aspect_ratio(framebuffer, selection->first_corner, cursor);
        int32_t x = (selection->first_corner.x < constrained.x) ? selection->first_corner.x : constrained.x;
        int32_t y = (selection->first_corner.y < constrained.y) ? selection->first_corner.y : constrained.y;
        int32_t width = (selection->first_corner.x > constrained.x) ?
            selection->first_corner.x - constrained.x + 1 :
            constrained.x - selection->first_corner.x + 1;
        int32_t height = (selection->first_corner.y > constrained.y) ?
            selection->first_corner.y - constrained.y + 1 :
            constrained.y - selection->first_corner.y + 1;

        if (fractus_graphics_rect(framebuffer, (fractus_rect_i32){x, y, width, height}, 15u) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return FRACTUS_STATUS_OK;
}

int fractus_app_apply_complex_selection(
    const fractus_framebuffer *framebuffer,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    fractus_hp_window *precise,
    fractus_point_i32 first,
    fractus_point_i32 second)
{
    fractus_point_i32 constrained_second;
    int32_t x_min, x_max, y_min, y_max;
    fractus_hp_window local = {0};
    fractus_hp_window *window = (precise != NULL) ? precise : &local;

    if (framebuffer == NULL || xmin == NULL || xmax == NULL || ymin == NULL || ymax == NULL ||
        !framebuffer->initialized || framebuffer->size.width < 2u || framebuffer->size.height < 2u) {
        return 0;
    }

    constrained_second = fractus_app_constrain_selection_aspect_ratio(framebuffer, first, second);

    x_min = (first.x < constrained_second.x) ? first.x : constrained_second.x;
    x_max = (first.x > constrained_second.x) ? first.x : constrained_second.x;
    y_min = (first.y < constrained_second.y) ? first.y : constrained_second.y;
    y_max = (first.y > constrained_second.y) ? first.y : constrained_second.y;

    if (x_min == x_max || y_min == y_max) {
        return 0;
    }

    fractus_hp_window_adopt_doubles(window, *xmin, *xmax, *ymin, *ymax);
    if (!fractus_hp_plane_apply_selection(
            window,
            framebuffer->size.width,
            framebuffer->size.height,
            x_min,
            x_max,
            y_min,
            y_max)) {
        return 0;
    }
    fractus_hp_window_publish_doubles(window, xmin, xmax, ymin, ymax);
    return 1;
}

void fractus_app_zoom_history_clear(fractus_app_zoom_history *history)
{
    if (history == NULL) {
        return;
    }

    memset(history, 0, sizeof(*history));
    history->cursor = -1;
}

static void fractus_app_zoom_frame_store(
    fractus_app_zoom_frame *frame,
    double xmin,
    double xmax,
    double ymin,
    double ymax,
    const fractus_hp_window *precise)
{
    fractus_hp_window window = {0};

    if (precise != NULL) {
        window = *precise;
    }
    fractus_hp_window_adopt_doubles(&window, xmin, xmax, ymin, ymax);
    if (window.valid) {
        frame->xmin = window.xmin.hi;
        frame->xmax = window.xmax.hi;
        frame->ymin = window.ymin.hi;
        frame->ymax = window.ymax.hi;
    } else {
        frame->xmin = xmin;
        frame->xmax = xmax;
        frame->ymin = ymin;
        frame->ymax = ymax;
    }
    frame->precise = window;
}

static int fractus_app_zoom_frame_matches(
    const fractus_app_zoom_frame *frame,
    double xmin,
    double xmax,
    double ymin,
    double ymax,
    const fractus_hp_window *precise)
{
    fractus_app_zoom_frame incoming;

    fractus_app_zoom_frame_store(&incoming, xmin, xmax, ymin, ymax, precise);
    return frame->xmin == incoming.xmin &&
        frame->xmax == incoming.xmax &&
        frame->ymin == incoming.ymin &&
        frame->ymax == incoming.ymax &&
        fractus_hp_window_equal(&frame->precise, &incoming.precise);
}

void fractus_app_zoom_history_reset(
    fractus_app_zoom_history *history,
    double xmin,
    double xmax,
    double ymin,
    double ymax,
    const fractus_hp_window *precise)
{
    fractus_app_zoom_frame frame;

    if (history == NULL) {
        return;
    }

    fractus_app_zoom_history_clear(history);
    fractus_app_zoom_frame_store(&frame, xmin, xmax, ymin, ymax, precise);
    if (!fractus_hp_window_spans_positive(&frame.precise)) {
        return;
    }

    history->frames[0] = frame;
    history->count = 1;
    history->cursor = 0;
}

int fractus_app_zoom_history_push(
    fractus_app_zoom_history *history,
    double xmin,
    double xmax,
    double ymin,
    double ymax,
    const fractus_hp_window *precise)
{
    fractus_app_zoom_frame frame;
    const fractus_app_zoom_frame *current;

    if (history == NULL) {
        return 0;
    }

    fractus_app_zoom_frame_store(&frame, xmin, xmax, ymin, ymax, precise);
    if (!fractus_hp_window_spans_positive(&frame.precise)) {
        return 0;
    }

    if (history->count <= 0 || history->cursor < 0 || history->cursor >= history->count) {
        fractus_app_zoom_history_reset(history, xmin, xmax, ymin, ymax, precise);
        return history->count == 1;
    }

    current = &history->frames[history->cursor];
    if (fractus_app_zoom_frame_matches(current, xmin, xmax, ymin, ymax, precise)) {
        return 0;
    }

    history->count = history->cursor + 1;
    if (history->count == FRACTUS_APP_ZOOM_HISTORY_CAPACITY) {
        memmove(
            &history->frames[0],
            &history->frames[1],
            (size_t)(FRACTUS_APP_ZOOM_HISTORY_CAPACITY - 1) * sizeof(history->frames[0]));
        history->count = FRACTUS_APP_ZOOM_HISTORY_CAPACITY - 1;
        history->cursor = history->count - 1;
    }

    history->frames[history->count] = frame;
    history->count++;
    history->cursor = history->count - 1;
    return 1;
}

static int fractus_app_zoom_history_recall(
    fractus_app_zoom_history *history,
    int cursor,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    fractus_hp_window *precise)
{
    const fractus_app_zoom_frame *frame;

    if (history == NULL || xmin == NULL || xmax == NULL || ymin == NULL || ymax == NULL ||
        cursor < 0 || cursor >= history->count) {
        return 0;
    }

    history->cursor = cursor;
    frame = &history->frames[cursor];
    *xmin = frame->xmin;
    *xmax = frame->xmax;
    *ymin = frame->ymin;
    *ymax = frame->ymax;
    if (precise != NULL) {
        *precise = frame->precise;
    }
    return 1;
}

int fractus_app_zoom_history_back(
    fractus_app_zoom_history *history,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    fractus_hp_window *precise)
{
    if (history == NULL || history->cursor <= 0) {
        return 0;
    }

    return fractus_app_zoom_history_recall(history, history->cursor - 1, xmin, xmax, ymin, ymax, precise);
}

int fractus_app_zoom_history_forward(
    fractus_app_zoom_history *history,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    fractus_hp_window *precise)
{
    if (history == NULL || history->cursor < 0 || history->cursor + 1 >= history->count) {
        return 0;
    }

    return fractus_app_zoom_history_recall(history, history->cursor + 1, xmin, xmax, ymin, ymax, precise);
}

int fractus_app_handle_zone_selection_input(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    const fractus_ui_context *ui,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    fractus_hp_window *precise,
    fractus_app_zone_selection *selection,
    fractus_app_zoom_history *zoom_history)
{
    fractus_point_i32 selected_point;

    if (platform == NULL || framebuffer == NULL || ui == NULL ||
        xmin == NULL || xmax == NULL || ymin == NULL || ymax == NULL || selection == NULL) {
        return 0;
    }

    if (ui->key_press_pending && (ui->key_pressed == 's' || ui->key_pressed == 'S')) {
        selection->active = 1;
        selection->has_first_corner = 0;
    }

    if (!selection->active) {
        return 0;
    }

    if ((ui->key_press_pending && ui->key_pressed == 27u) ||
        (ui->press_pending && ui->press_event.buttons.right)) {
        selection->active = 0;
        selection->has_first_corner = 0;
        return 0;
    }

    if (ui->press_pending && ui->press_event.buttons.left &&
        fractus_app_map_drawing_window_point(platform, framebuffer, ui->press_event.position, &selected_point)) {
        if (!selection->has_first_corner) {
            selection->first_corner = selected_point;
            selection->has_first_corner = 1;
        } else if (fractus_app_apply_complex_selection(
                       framebuffer, xmin, xmax, ymin, ymax, precise, selection->first_corner, selected_point)) {
            selection->active = 0;
            selection->has_first_corner = 0;
            (void)fractus_app_zoom_history_push(zoom_history, *xmin, *xmax, *ymin, *ymax, precise);
            return 1;
        }
    }

    return 0;
}
