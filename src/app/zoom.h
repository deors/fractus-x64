#ifndef FRACTUS_APP_ZOOM_H
#define FRACTUS_APP_ZOOM_H

#include "app/app.h"

void fractus_app_seed_zoom_history(
    fractus_app_zoom_history *history,
    fractus_app_view view,
    const fractus_mandelbrot_params *mandelbrot,
    const fractus_mandelbrot_dem_params *mandelbrot_dem,
    const fractus_julia_params *julia,
    const fractus_julia_dem_params *julia_dem,
    const fractus_biomorph_params *biomorph);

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
    int *biomorph_needs_render);

void fractus_app_commit_plane_drag(
    int *drag_active,
    int *drag_moved,
    fractus_app_view drag_view,
    fractus_app_zoom_history *history,
    const fractus_mandelbrot_params *mandelbrot,
    const fractus_mandelbrot_dem_params *mandelbrot_dem,
    const fractus_julia_params *julia,
    const fractus_julia_dem_params *julia_dem,
    const fractus_biomorph_params *biomorph);

int fractus_app_pan_start(const fractus_platform_context *platform, const fractus_framebuffer *fb,
    const fractus_ui_context *ui, fractus_point_i32 *pixel);
int fractus_app_pan_position(const fractus_platform_context *platform, const fractus_framebuffer *fb,
    const fractus_ui_context *ui, fractus_point_i32 *pixel);
int fractus_app_pan_finished(const fractus_ui_context *ui);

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
    int *biomorph_needs_render);

int fractus_app_map_drawing_window_point(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    fractus_point_i32 window_point,
    fractus_point_i32 *framebuffer_point);

int fractus_app_map_drawing_window_point_unclamped(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    fractus_point_i32 window_point,
    fractus_point_i32 *framebuffer_point);

fractus_point_i32 fractus_app_constrain_selection_aspect_ratio(
    const fractus_framebuffer *framebuffer,
    fractus_point_i32 first,
    fractus_point_i32 current);

fractus_status fractus_app_draw_zone_selection_overlay(
    const fractus_platform_context *platform,
    fractus_framebuffer *framebuffer,
    const fractus_ui_context *ui,
    const fractus_app_zone_selection *selection);

int fractus_app_apply_complex_selection(
    const fractus_framebuffer *framebuffer,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    fractus_hp_window *precise,
    fractus_point_i32 first,
    fractus_point_i32 second);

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
    fractus_app_zoom_history *zoom_history);

void fractus_app_zoom_history_clear(fractus_app_zoom_history *history);

void fractus_app_zoom_history_reset(
    fractus_app_zoom_history *history,
    double xmin,
    double xmax,
    double ymin,
    double ymax,
    const fractus_hp_window *precise);

int fractus_app_zoom_history_push(
    fractus_app_zoom_history *history,
    double xmin,
    double xmax,
    double ymin,
    double ymax,
    const fractus_hp_window *precise);

int fractus_app_zoom_history_back(
    fractus_app_zoom_history *history,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    fractus_hp_window *precise);

int fractus_app_zoom_history_forward(
    fractus_app_zoom_history *history,
    double *xmin,
    double *xmax,
    double *ymin,
    double *ymax,
    fractus_hp_window *precise);

#endif
