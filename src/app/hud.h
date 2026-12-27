#ifndef FRACTUS_APP_HUD_H
#define FRACTUS_APP_HUD_H

#include "app/app.h"

void fractus_app_fill_drawing_hud(
    fractus_app_view view,
    const fractus_platform_context *platform,
    const fractus_framebuffer *drawing,
    const fractus_ui_context *ui,
    const fractus_mandelbrot_params *mandelbrot,
    const fractus_mandelbrot_dem_params *mandelbrot_dem,
    const fractus_julia_params *julia,
    const fractus_julia_dem_params *julia_dem,
    const fractus_biomorph_params *biomorph,
    const fractus_plasma_params *plasma_rectangular,
    const fractus_plasma_circular_params *plasma_circular,
    const fractus_attractor_3d_params *lorenz,
    const fractus_graphic_metadata *loaded_metadata,
    int has_loaded_metadata,
    uint32_t render_ms,
    int has_render_time,
    double fps,
    fractus_app_drawing_hud *hud);

fractus_status fractus_app_draw_drawing_footer(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *text);

fractus_status fractus_app_draw_drawing_hud(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_app_drawing_hud *hud);

fractus_status fractus_app_draw_render_progress(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    uint32_t percent);

fractus_status fractus_app_draw_drawing_footer_ex(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *default_text,
    const char *saved_filename,
    int allow_selection);

fractus_status fractus_app_draw_save_feedback(
    fractus_framebuffer *framebuffer,
    uint32_t frame);

fractus_status fractus_app_draw_graphic_metadata_panel(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_graphic_metadata *metadata,
    int above_footer);

#endif
