#include "app/file_browser.h"
#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "app/fractal.h"

#include <stdio.h>
#include <string.h>
#include "app/navigation.h"

static const fractus_app_menu_entry fractus_app_main_menu_controls[] = {
    {FRACTUS_APP_RECT(10, 70, 312, 90), 11u, 0u, "Conjunto de Benoit B. Mandelbrot"},
    {FRACTUS_APP_RECT(10, 90, 312, 110), 11u, 0u, "Conjuntos de Gaston Julia"},
    {FRACTUS_APP_RECT(10, 110, 312, 130), 11u, 0u, "Biomorfos de Clifford A. Pickover"},
    {FRACTUS_APP_RECT(10, 130, 312, 150), 11u, 0u, "Fractales por el método de plasma"},
    {FRACTUS_APP_RECT(10, 150, 312, 170), 11u, 0u, "Atractores dinámicos"},
    {FRACTUS_APP_RECT(10, 170, 312, 190), 11u, 0u, "Curvas fractales sencillas"},
    {FRACTUS_APP_RECT(10, 190, 312, 210), 11u, 0u, "Otros conjuntos fractales"},
    {FRACTUS_APP_RECT(10, 210, 312, 230), 11u, 0u, "Modelos fractales naturales"},
    {FRACTUS_APP_RECT(10, 230, 312, 250), 11u, 0u, "Lenguajes 0-L"},
    {FRACTUS_APP_RECT(10, 250, 312, 270), 11u, 0u, "Sistemas de función iterada (IFS)"},
    {FRACTUS_APP_RECT(327, 70, 629, 90), 3u, 15u, "Cargar un dibujo"},
    {FRACTUS_APP_RECT(327, 90, 629, 110), 3u, 15u, "Grabar automáticamente el dibujo siguiente"},
    {FRACTUS_APP_RECT(327, 130, 629, 150), 3u, 15u, "Cargar una paleta"},
    {FRACTUS_APP_RECT(327, 150, 629, 170), 3u, 15u, "Grabar la paleta actual"},
    {FRACTUS_APP_RECT(327, 170, 629, 190), 3u, 15u, "Cargar la paleta de un dibujo"},
    {FRACTUS_APP_RECT(327, 190, 629, 210), 3u, 15u, "Cambiar la paleta de un dibujo"},
    {FRACTUS_APP_RECT(327, 210, 629, 230), 3u, 15u, "Mostrar la paleta actual"},
    {FRACTUS_APP_RECT(327, 230, 629, 250), 3u, 15u, "Modificar un color de la paleta"},
    {FRACTUS_APP_RECT(327, 250, 629, 270), 3u, 15u, "Copiar un color de la paleta"},
    {FRACTUS_APP_RECT(327, 270, 629, 290), 3u, 15u, "Crear un gradiente"},
    {FRACTUS_APP_RECT(327, 290, 629, 310), 3u, 15u, "Restaurar la paleta por defecto"},
    {FRACTUS_APP_RECT(327, 334, 629, 354), 5u, 15u, "Resolución de los dibujos"},
    {FRACTUS_APP_RECT(327, 354, 629, 374), 5u, 15u, "Formato de los dibujos"},
    {FRACTUS_APP_RECT(327, 374, 629, 394), 5u, 15u, "Parámetros por defecto de conjuntos fractales"},
    {FRACTUS_APP_RECT(327, 394, 629, 414), 5u, 15u, "Restaurar parámetros de los conjuntos"},
    {FRACTUS_APP_RECT(10, 448, 130, 468), 8u, 0u, "Ayuda"},
    {FRACTUS_APP_RECT(509, 448, 629, 468), 8u, 0u, "Acerca de..."},
    {FRACTUS_APP_RECT(260, 448, 380, 468), 0u, 15u, "Salir del programa"}
};

static fractus_status fractus_app_draw_main_menu_frame(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts)
{
    if (framebuffer == NULL || fonts == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_framebuffer_clear(framebuffer, 8u) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, 0, 0, 639, 479) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_frame(framebuffer, 4, 4, 635, 52) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_FRANCE, 320, 5, 0u, "Fractus-x64") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, 320, 30, 0u, "Dibujo de conjuntos fractales") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, 5, 60, 318, 275, 8u, 0u, "Tipos de conjuntos") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, 322, 60, 635, 316, 8u, 0u, "Gráficos y colores") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, 322, 324, 635, 420, 8u, 0u, "Configuración por defecto") != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_app_draw_main_menu_controls(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_app_menu_entry *controls,
    size_t control_count,
    int active_index)
{
    size_t i;

    if (framebuffer == NULL || fonts == NULL || controls == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0u; i < control_count; ++i) {
        if (fractus_ui_draw_button(framebuffer, fonts, &controls[i], active_index == (int)i) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_render_main_menu(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    int active_index)
{
    if (fractus_app_draw_main_menu_frame(framebuffer, fonts) != FRACTUS_STATUS_OK ||
        fractus_app_draw_main_menu_controls(
            framebuffer,
            fonts,
            fractus_app_main_menu_controls,
            FRACTUS_APP_ARRAY_COUNT(fractus_app_main_menu_controls),
            active_index) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_main_menu_view(
    const fractus_platform_context *platform,
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *drawing_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_app_view *view,
    int *running,
    fractus_config *config,
    fractus_config *config_draft,
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_mandelbrot_dem_params *mandelbrot_dem_params,
    fractus_julia_params *julia_params,
    fractus_julia_dem_params *julia_dem_params,
    fractus_biomorph_params *biomorph_params,
    fractus_biomorph_params *biomorph_pending,
    fractus_plasma_params *plasma_rectangular_params,
    fractus_plasma_circular_params *plasma_circular_params,
    fractus_plasma_params *plasma_fractint_params,
    fractus_lorenz_params *lorenz_params,
    fractus_app_attractor_method *attractor_selected_method,
    fractus_app_biomorph_fields *biomorph_fields,
    fractus_ui_numeric_field *iterations_field,
    fractus_ui_numeric_field *escape_radius_field,
    fractus_ui_numeric_field *biomorph_iterations_field,
    fractus_ui_numeric_field *biomorph_radius_field,
    fractus_ui_numeric_field *biomorph_cutoff_field,
    fractus_ui_numeric_field *plasma_rect_seed_field,
    fractus_ui_numeric_field *plasma_fractint_seed_field,
    fractus_ui_numeric_field *plasma_fractint_grain_field,
    fractus_ui_numeric_field *plasma_circ_seed_field,
    fractus_ui_numeric_field *plasma_rect_dispersion_field,
    fractus_ui_numeric_field *plasma_circ_count_field,
    fractus_ui_numeric_field *plasma_circ_radius_field,
    fractus_app_graphic_file *graphic_files,
    size_t *graphic_file_count,
    size_t *graphic_file_page,
    fractus_app_palette_file *palette_files,
    size_t *palette_file_count,
    size_t *palette_file_page,
    char *runtime_error_message,
    size_t runtime_error_message_size,
    char *cfg_path,
    int *save_next_graphic)
{
    fractus_ui_menu_option menu_options[FRACTUS_APP_ARRAY_COUNT(fractus_app_main_menu_controls)];
    int selected_menu = -1;
    int cancelled = 0;
    size_t i;

    if (platform == NULL
        || framebuffer == NULL
        || drawing_framebuffer == NULL
        || fonts == NULL
        || ui == NULL
        || view == NULL
        || running == NULL
        || config == NULL
        || config_draft == NULL
        || mandelbrot_params == NULL
        || mandelbrot_dem_params == NULL
        || julia_params == NULL
        || julia_dem_params == NULL
        || biomorph_params == NULL
        || biomorph_pending == NULL
        || plasma_rectangular_params == NULL
        || plasma_circular_params == NULL
        || plasma_fractint_params == NULL
        || lorenz_params == NULL
        || attractor_selected_method == NULL
        || biomorph_fields == NULL
        || iterations_field == NULL
        || escape_radius_field == NULL
        || biomorph_iterations_field == NULL
        || biomorph_radius_field == NULL
        || biomorph_cutoff_field == NULL
        || plasma_rect_seed_field == NULL
        || plasma_fractint_seed_field == NULL
        || plasma_fractint_grain_field == NULL
        || plasma_circ_seed_field == NULL
        || plasma_rect_dispersion_field == NULL
        || plasma_circ_count_field == NULL
        || plasma_circ_radius_field == NULL
        || graphic_files == NULL
        || graphic_file_count == NULL
        || graphic_file_page == NULL
        || palette_files == NULL
        || palette_file_count == NULL
        || palette_file_page == NULL
        || runtime_error_message == NULL
        || cfg_path == NULL
        || save_next_graphic == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0u; i < FRACTUS_APP_ARRAY_COUNT(fractus_app_main_menu_controls); ++i) {
        menu_options[i].bounds = fractus_app_main_menu_controls[i].bounds;
    }

    /* 1. Contenedor exterior. */
    if (fractus_app_draw_main_menu_frame(framebuffer, fonts) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 2. Textos y controles. */
    if (fractus_app_draw_main_menu_controls(
            framebuffer,
            fonts,
            fractus_app_main_menu_controls,
            FRACTUS_APP_ARRAY_COUNT(fractus_app_main_menu_controls),
            fractus_ui_active_menu_index(ui, menu_options, FRACTUS_APP_ARRAY_COUNT(menu_options))) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones de botones. */
    if (fractus_ui_menu(ui, menu_options, FRACTUS_APP_ARRAY_COUNT(menu_options), &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == FRACTUS_APP_MENU_EXIT_INDEX) {
            *running = 0;
        } else if (selected_menu == 0) {
            *view = FRACTUS_APP_VIEW_MANDELBROT_MENU;
        } else if (selected_menu == 1) {
            *view = FRACTUS_APP_VIEW_JULIA_MENU;
        } else if (selected_menu == 2) {
            *biomorph_pending = *biomorph_params;
            fractus_app_init_biomorph_fields(
                biomorph_fields,
                biomorph_pending->xmin,
                biomorph_pending->xmax,
                biomorph_pending->ymin,
                biomorph_pending->ymax,
                biomorph_pending->constant_real,
                biomorph_pending->constant_imag,
                biomorph_pending->max_iterations,
                biomorph_pending->escape_radius_squared,
                biomorph_pending->cutoff);
            *view = FRACTUS_APP_VIEW_BIOMORPH_CONFIG;
        } else if (selected_menu == 3) {
            *view = FRACTUS_APP_VIEW_PLASMA_MENU;
        } else if (selected_menu == 4) {
            *attractor_selected_method = FRACTUS_APP_ATTRACTOR_METHOD_NONE;
            *view = FRACTUS_APP_VIEW_ATTRACTORS_MENU;
        } else if (selected_menu == FRACTUS_APP_MENU_VIDEO_INDEX) {
            *config_draft = *config;
            *view = FRACTUS_APP_VIEW_VIDEO_CONFIG;
        } else if (selected_menu == FRACTUS_APP_MENU_GRAPHIC_FORMAT_INDEX) {
            *config_draft = *config;
            *view = FRACTUS_APP_VIEW_GRAPHIC_FORMAT_CONFIG;
        } else if (selected_menu == FRACTUS_APP_MENU_FRACTALS_CONFIG_INDEX) {
            *config_draft = *config;
            fractus_app_init_fractals_default_config_fields(
                config_draft,
                iterations_field,
                escape_radius_field,
                biomorph_iterations_field,
                biomorph_radius_field,
                biomorph_cutoff_field);
            fractus_app_init_fractals_plasma_config_fields(
                config_draft,
                plasma_rect_seed_field,
                plasma_rect_dispersion_field,
                plasma_fractint_seed_field,
                plasma_fractint_grain_field,
                plasma_circ_seed_field,
                plasma_circ_count_field,
                plasma_circ_radius_field);
            *view = FRACTUS_APP_VIEW_FRACTALS_DEFAULT_CONFIG;
        } else if (selected_menu == FRACTUS_APP_MENU_LOAD_GRAPHIC_INDEX) {
            *graphic_file_count = fractus_app_list_graphic_files(platform, graphic_files, FRACTUS_APP_GRAPHIC_FILE_CAPACITY);
            *graphic_file_page = 0u;
            *view = FRACTUS_APP_VIEW_LOAD_GRAPHIC;
        } else if (selected_menu == FRACTUS_APP_MENU_SAVE_NEXT_GRAPHIC_INDEX) {
            *save_next_graphic = 1;
            fractus_app_log("runtime: next graphic save armed");
        } else if (selected_menu == FRACTUS_APP_MENU_LOAD_PALETTE_INDEX) {
            *palette_file_count = fractus_app_list_palette_files(platform, palette_files, FRACTUS_APP_PALETTE_FILE_CAPACITY);
            *palette_file_page = 0u;
            *view = FRACTUS_APP_VIEW_LOAD_PALETTE;
        } else if (selected_menu == FRACTUS_APP_MENU_SAVE_PALETTE_INDEX) {
            fractus_status save_status = fractus_app_save_current_palette_file(platform, drawing_framebuffer, config, cfg_path);
            if (save_status != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: saving current palette failed");
                if (save_status == FRACTUS_STATUS_UNSUPPORTED) {
                    (void)fractus_app_set_message(
                        runtime_error_message,
                        runtime_error_message_size,
                        "No hay nombres libres de fractus0001.drsp a fractus9999.drsp.");
                    *view = FRACTUS_APP_VIEW_ERROR;
                }
            }
        } else if (selected_menu == FRACTUS_APP_MENU_LOAD_GRAPHIC_PALETTE_INDEX) {
            *graphic_file_count = fractus_app_list_graphic_files(platform, graphic_files, FRACTUS_APP_GRAPHIC_FILE_CAPACITY);
            *graphic_file_page = 0u;
            *view = FRACTUS_APP_VIEW_LOAD_GRAPHIC_PALETTE;
        } else if (selected_menu == FRACTUS_APP_MENU_CHANGE_GRAPHIC_PALETTE_INDEX) {
            *graphic_file_count = fractus_app_list_graphic_files(platform, graphic_files, FRACTUS_APP_GRAPHIC_FILE_CAPACITY);
            *graphic_file_page = 0u;
            *view = FRACTUS_APP_VIEW_CHANGE_GRAPHIC_PALETTE_GRAPHIC;
        } else if (selected_menu == FRACTUS_APP_MENU_PALETTE_INDEX) {
            *view = FRACTUS_APP_VIEW_PALETTE;
        } else if (selected_menu == FRACTUS_APP_MENU_EDIT_PALETTE_COLOR_INDEX) {
            *view = FRACTUS_APP_VIEW_PALETTE_EDIT_SELECT;
        } else if (selected_menu == FRACTUS_APP_MENU_COPY_PALETTE_COLOR_INDEX) {
            *view = FRACTUS_APP_VIEW_PALETTE_COPY_SOURCE;
        } else if (selected_menu == FRACTUS_APP_MENU_GRADIENT_PALETTE_INDEX) {
            *view = FRACTUS_APP_VIEW_PALETTE_GRADIENT_FIRST;
        } else if (selected_menu == FRACTUS_APP_MENU_RESTORE_PALETTE_INDEX) {
            if (fractus_app_restore_default_palette(platform, drawing_framebuffer, config, cfg_path) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: restoring default palette failed");
            }
        } else if (selected_menu == FRACTUS_APP_MENU_RESTORE_FRACTALS_CONFIG_INDEX) {
            fractus_app_reset_fractal_parameters(
                mandelbrot_params,
                mandelbrot_dem_params,
                julia_params,
                julia_dem_params,
                biomorph_params,
                plasma_rectangular_params,
                plasma_circular_params,
                plasma_fractint_params,
                lorenz_params,
                config);
            fractus_app_log("runtime: default fractal parameters restored");
        } else if (selected_menu == FRACTUS_APP_MENU_ABOUT_INDEX) {
            *view = FRACTUS_APP_VIEW_ABOUT;
        }
    }

    return FRACTUS_STATUS_OK;
}
