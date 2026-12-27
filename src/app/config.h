#ifndef FRACTUS_X64_APP_CONFIG_H
#define FRACTUS_X64_APP_CONFIG_H

#include "app/app.h"
#include "app/commons.h"
#include "core/attractors.h"

typedef enum fractus_app_fractals_config_action {
    FRACTUS_APP_FRACTALS_CONFIG_ITER_DEC = 0,
    FRACTUS_APP_FRACTALS_CONFIG_ITER_INC,
    FRACTUS_APP_FRACTALS_CONFIG_ESCAPE_DEC,
    FRACTUS_APP_FRACTALS_CONFIG_ESCAPE_INC,
    FRACTUS_APP_FRACTALS_CONFIG_BIO_ITER_DEC,
    FRACTUS_APP_FRACTALS_CONFIG_BIO_ITER_INC,
    FRACTUS_APP_FRACTALS_CONFIG_BIO_RADIUS_DEC,
    FRACTUS_APP_FRACTALS_CONFIG_BIO_RADIUS_INC,
    FRACTUS_APP_FRACTALS_CONFIG_BIO_CUTOFF_DEC,
    FRACTUS_APP_FRACTALS_CONFIG_BIO_CUTOFF_INC,
    FRACTUS_APP_FRACTALS_CONFIG_PREVIOUS,
    FRACTUS_APP_FRACTALS_CONFIG_SAVE,
    FRACTUS_APP_FRACTALS_CONFIG_NEXT,
    FRACTUS_APP_FRACTALS_CONFIG_CANCEL
} fractus_app_fractals_config_action;

typedef enum fractus_app_fractals_plasma_config_action {
    FRACTUS_APP_FRACTALS_PLASMA_RECT_SEED_DEC = 0,
    FRACTUS_APP_FRACTALS_PLASMA_RECT_SEED_INC,
    FRACTUS_APP_FRACTALS_PLASMA_RECT_DISP_DEC,
    FRACTUS_APP_FRACTALS_PLASMA_RECT_DISP_INC,
    FRACTUS_APP_FRACTALS_PLASMA_FRACTINT_SEED_DEC,
    FRACTUS_APP_FRACTALS_PLASMA_FRACTINT_SEED_INC,
    FRACTUS_APP_FRACTALS_PLASMA_FRACTINT_GRAIN_DEC,
    FRACTUS_APP_FRACTALS_PLASMA_FRACTINT_GRAIN_INC,
    FRACTUS_APP_FRACTALS_PLASMA_CIRC_SEED_DEC,
    FRACTUS_APP_FRACTALS_PLASMA_CIRC_SEED_INC,
    FRACTUS_APP_FRACTALS_PLASMA_CIRC_COUNT_DEC,
    FRACTUS_APP_FRACTALS_PLASMA_CIRC_COUNT_INC,
    FRACTUS_APP_FRACTALS_PLASMA_CIRC_RADIUS_DEC,
    FRACTUS_APP_FRACTALS_PLASMA_CIRC_RADIUS_INC,
    FRACTUS_APP_FRACTALS_PLASMA_PREVIOUS,
    FRACTUS_APP_FRACTALS_PLASMA_SAVE,
    FRACTUS_APP_FRACTALS_PLASMA_NEXT,
    FRACTUS_APP_FRACTALS_PLASMA_CANCEL
} fractus_app_fractals_plasma_config_action;

void fractus_app_fill_fractals_page_buttons(
    fractus_app_menu_entry *entries,
    int32_t x0,
    int32_t y,
    int previous_enabled,
    int next_enabled);

void fractus_app_save_fractals_default_config(
    fractus_config *config,
    const fractus_config *config_draft,
    fractus_framebuffer *palette_framebuffer,
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_mandelbrot_dem_params *mandelbrot_dem_params,
    fractus_julia_params *julia_params,
    fractus_julia_dem_params *julia_dem_params,
    fractus_biomorph_params *biomorph_params,
    fractus_plasma_params *plasma_rectangular_params,
    fractus_plasma_circular_params *plasma_circular_params,
    fractus_plasma_params *plasma_fractint_params,
    const char *cfg_path);

fractus_status fractus_app_apply_config(
    fractus_framebuffer *framebuffer,
    const fractus_config *config);

void fractus_app_apply_numeric_config(
    const fractus_config *config,
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_julia_params *julia_params,
    fractus_biomorph_params *biomorph_params,
    fractus_plasma_params *plasma_rectangular_params,
    fractus_plasma_circular_params *plasma_circular_params,
    fractus_plasma_params *plasma_fractint_params);

void fractus_app_reset_fractal_parameters(
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_mandelbrot_dem_params *mandelbrot_dem_params,
    fractus_julia_params *julia_params,
    fractus_julia_dem_params *julia_dem_params,
    fractus_biomorph_params *biomorph_params,
    fractus_plasma_params *plasma_rectangular_params,
    fractus_plasma_circular_params *plasma_circular_params,
    fractus_plasma_params *plasma_fractint_params,
    fractus_attractor_3d_params *lorenz_params,
    const fractus_config *config);

void fractus_app_capture_palette_to_config(
    const fractus_framebuffer *framebuffer,
    fractus_config *config);

fractus_status fractus_app_save_config(
    const char *path,
    const fractus_framebuffer *framebuffer,
    fractus_config *config);

fractus_status fractus_app_persist_current_palette(
    const char *cfg_path,
    const fractus_framebuffer *framebuffer,
    fractus_config *config);

fractus_status fractus_app_load_assets(
    const fractus_platform_context *platform,
    fractus_framebuffer *framebuffer,
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_julia_params *julia_params,
    fractus_biomorph_params *biomorph_params,
    fractus_plasma_params *plasma_rectangular_params,
    fractus_plasma_circular_params *plasma_circular_params,
    fractus_plasma_params *plasma_fractint_params,
    fractus_config *config,
    char *cfg_path,
    size_t cfg_path_size,
    int *config_notice);

void fractus_app_init_fractals_default_config_fields(
    const fractus_config *config,
    fractus_ui_numeric_field *iterations_field,
    fractus_ui_numeric_field *escape_radius_field,
    fractus_ui_numeric_field *biomorph_iterations_field,
    fractus_ui_numeric_field *biomorph_radius_field,
    fractus_ui_numeric_field *biomorph_cutoff_field);

void fractus_app_init_fractals_plasma_config_fields(
    const fractus_config *config,
    fractus_ui_numeric_field *plasma_rect_seed_field,
    fractus_ui_numeric_field *plasma_rect_dispersion_field,
    fractus_ui_numeric_field *plasma_fractint_seed_field,
    fractus_ui_numeric_field *plasma_fractint_grain_field,
    fractus_ui_numeric_field *plasma_circ_seed_field,
    fractus_ui_numeric_field *plasma_circ_count_field,
    fractus_ui_numeric_field *plasma_circ_radius_field);

fractus_status fractus_app_run_fractals_default_config_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_config *config,
    fractus_config *config_draft,
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_mandelbrot_dem_params *mandelbrot_dem_params,
    fractus_julia_params *julia_params,
    fractus_julia_dem_params *julia_dem_params,
    fractus_biomorph_params *biomorph_params,
    fractus_plasma_params *plasma_rectangular_params,
    fractus_plasma_circular_params *plasma_circular_params,
    fractus_plasma_params *plasma_fractint_params,
    const char *cfg_path,
    fractus_ui_numeric_field *iterations_field,
    fractus_ui_numeric_field *escape_radius_field,
    fractus_ui_numeric_field *biomorph_iterations_field,
    fractus_ui_numeric_field *biomorph_radius_field,
    fractus_ui_numeric_field *biomorph_cutoff_field,
    fractus_app_view *view);

fractus_status fractus_app_run_fractals_plasma_config_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_config *config,
    fractus_config *config_draft,
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_mandelbrot_dem_params *mandelbrot_dem_params,
    fractus_julia_params *julia_params,
    fractus_julia_dem_params *julia_dem_params,
    fractus_biomorph_params *biomorph_params,
    fractus_plasma_params *plasma_rectangular_params,
    fractus_plasma_circular_params *plasma_circular_params,
    fractus_plasma_params *plasma_fractint_params,
    const char *cfg_path,
    fractus_ui_numeric_field *plasma_rect_seed_field,
    fractus_ui_numeric_field *plasma_rect_dispersion_field,
    fractus_ui_numeric_field *plasma_fractint_seed_field,
    fractus_ui_numeric_field *plasma_fractint_grain_field,
    fractus_ui_numeric_field *plasma_circ_seed_field,
    fractus_ui_numeric_field *plasma_circ_count_field,
    fractus_ui_numeric_field *plasma_circ_radius_field,
    fractus_app_view *view);

fractus_status fractus_app_run_graphic_format_config_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_config *config,
    fractus_config *config_draft,
    const char *cfg_path,
    fractus_app_view *view);

fractus_status fractus_app_run_video_config_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_config *config,
    fractus_config *config_draft,
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_julia_params *julia_params,
    fractus_biomorph_params *biomorph_params,
    const char *cfg_path,
    fractus_app_view *view);

#endif
