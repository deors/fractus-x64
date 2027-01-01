#include "app/file_browser.h"
#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "app/fractal.h"

#include <stdio.h>
#include <string.h>
#include "app/navigation.h"

enum main_menu_index {
    MENU_MANDELBROT,
    MENU_JULIA,
    MENU_NEWTON,
    MENU_BIOMORPH,
    MENU_TREES_SHRUBS,
    MENU_FERNS,
    MENU_PLASMA,
    MENU_MOUNTAINS,
    MENU_ATTRACTORS_3D,
    MENU_ATTRACTORS_2D,
    MENU_SIMPLE_CURVES,
    MENU_OTHER_FRACTALS,
    MENU_L_SYSTEMS,
    MENU_IFS,
    MENU_TURTLE,
    MENU_LOAD_GRAPHIC,
    MENU_SAVE_NEXT_GRAPHIC,
    MENU_LOAD_PALETTE,
    MENU_SAVE_PALETTE,
    MENU_LOAD_GRAPHIC_PALETTE,
    MENU_CHANGE_GRAPHIC_PALETTE,
    MENU_PALETTE,
    MENU_EDIT_PALETTE_COLOR,
    MENU_COPY_PALETTE_COLOR,
    MENU_GRADIENT_PALETTE,
    MENU_RESTORE_PALETTE,
    MENU_VIDEO,
    MENU_GRAPHIC_FORMAT,
    MENU_FRACTALS_CONFIG,
    MENU_RESTORE_FRACTALS_CONFIG,
    MENU_HELP,
    MENU_ABOUT,
    MENU_EXIT,
    MENU_COUNT
};

static const fractus_app_menu_entry fractus_app_main_menu_controls[MENU_COUNT] = {
    [MENU_MANDELBROT] = {FRACTUS_APP_RECT(13, 71, 310, 91), 11u, 0u, "Conjunto de Benoit B. Mandelbrot"},
    [MENU_JULIA] = {FRACTUS_APP_RECT(13, 91, 310, 111), 11u, 0u, "Conjuntos de Gaston Julia"},
    [MENU_NEWTON] = {FRACTUS_APP_RECT(13, 111, 310, 131), 11u, 0u, "Fractales de Newton-Raphson"},
    [MENU_BIOMORPH] = {FRACTUS_APP_RECT(13, 131, 310, 151), 11u, 0u, "Biomorfos de Clifford A. Pickover"},
    [MENU_TREES_SHRUBS] = {FRACTUS_APP_RECT(13, 151, 310, 171), 11u, 0u, "Árboles y arbustos de Hisao Honda"},
    [MENU_FERNS] = {FRACTUS_APP_RECT(13, 171, 310, 191), 11u, 0u, "Helechos de Michael F. Barnsley y variantes"},
    [MENU_PLASMA] = {FRACTUS_APP_RECT(13, 191, 310, 211), 11u, 0u, "Fractales por el método de plasma"},
    [MENU_MOUNTAINS] = {FRACTUS_APP_RECT(13, 211, 310, 231), 11u, 0u, "Montañas fractales de Fournier, Fussell y Carpenter"},
    [MENU_ATTRACTORS_3D] = {FRACTUS_APP_RECT(13, 231, 310, 251), 11u, 0u, "Atractores dinámicos 3D"},
    [MENU_ATTRACTORS_2D] = {FRACTUS_APP_RECT(13, 251, 310, 271), 11u, 0u, "Atractores dinámicos 2D"},
    [MENU_SIMPLE_CURVES] = {FRACTUS_APP_RECT(13, 271, 310, 291), 11u, 0u, "Curvas fractales sencillas"},
    [MENU_OTHER_FRACTALS] = {FRACTUS_APP_RECT(13, 291, 310, 311), 11u, 0u, "Otros conjuntos fractales"},
    [MENU_L_SYSTEMS] = {FRACTUS_APP_RECT(13, 339, 310, 359), 11u, 7u, "Lenguajes 0-L"},
    [MENU_IFS] = {FRACTUS_APP_RECT(13, 359, 310, 379), 11u, 7u, "Sistemas de función iterada (IFS)"},
    [MENU_TURTLE] = {FRACTUS_APP_RECT(13, 379, 310, 399), 11u, 7u, "Gráficos de tortuga"},
    [MENU_LOAD_GRAPHIC] = {FRACTUS_APP_RECT(330, 71, 627, 91), 3u, 15u, "Cargar un dibujo"},
    [MENU_SAVE_NEXT_GRAPHIC] = {FRACTUS_APP_RECT(330, 91, 627, 111), 3u, 15u, "Grabar automáticamente el dibujo siguiente"},
    [MENU_LOAD_PALETTE] = {FRACTUS_APP_RECT(330, 131, 627, 151), 3u, 15u, "Cargar una paleta"},
    [MENU_SAVE_PALETTE] = {FRACTUS_APP_RECT(330, 151, 627, 171), 3u, 15u, "Grabar la paleta actual"},
    [MENU_LOAD_GRAPHIC_PALETTE] = {FRACTUS_APP_RECT(330, 171, 627, 191), 3u, 15u, "Cargar la paleta de un dibujo"},
    [MENU_CHANGE_GRAPHIC_PALETTE] = {FRACTUS_APP_RECT(330, 191, 627, 211), 3u, 15u, "Cambiar la paleta de un dibujo"},
    [MENU_PALETTE] = {FRACTUS_APP_RECT(330, 211, 627, 231), 3u, 15u, "Mostrar la paleta actual"},
    [MENU_EDIT_PALETTE_COLOR] = {FRACTUS_APP_RECT(330, 231, 627, 251), 3u, 15u, "Modificar un color de la paleta"},
    [MENU_COPY_PALETTE_COLOR] = {FRACTUS_APP_RECT(330, 251, 627, 271), 3u, 15u, "Copiar un color de la paleta"},
    [MENU_GRADIENT_PALETTE] = {FRACTUS_APP_RECT(330, 271, 627, 291), 3u, 15u, "Crear un gradiente"},
    [MENU_RESTORE_PALETTE] = {FRACTUS_APP_RECT(330, 291, 627, 311), 3u, 15u, "Restaurar la paleta por defecto"},
    [MENU_VIDEO] = {FRACTUS_APP_RECT(330, 339, 627, 359), 5u, 15u, "Resolución de los dibujos"},
    [MENU_GRAPHIC_FORMAT] = {FRACTUS_APP_RECT(330, 359, 627, 379), 5u, 15u, "Formato de los dibujos"},
    [MENU_FRACTALS_CONFIG] = {FRACTUS_APP_RECT(330, 379, 627, 399), 5u, 15u, "Parámetros por defecto de conjuntos fractales"},
    [MENU_RESTORE_FRACTALS_CONFIG] = {FRACTUS_APP_RECT(330, 399, 627, 419), 5u, 15u, "Restaurar parámetros de los conjuntos"},
    [MENU_HELP] = {FRACTUS_APP_RECT(10, 448, 130, 468), 8u, 0u, "Ayuda"},
    [MENU_ABOUT] = {FRACTUS_APP_RECT(509, 448, 629, 468), 8u, 0u, "Acerca de..."},
    [MENU_EXIT] = {FRACTUS_APP_RECT(260, 448, 380, 468), 0u, 15u, "Salir del programa"}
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
        fractus_ui_draw_group_box(framebuffer, fonts, 5, 60, 318, 320, 8u, 0u, "Tipos de conjuntos") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, 5, 328, 318, 408, 8u, 0u, "Sandbox") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, 322, 60, 635, 320, 8u, 0u, "Gráficos y colores") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, 322, 328, 635, 428, 8u, 0u, "Configuración por defecto") != FRACTUS_STATUS_OK) {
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
    fractus_attractor_3d_params *lorenz_params,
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

    /* Opciones pendientes de implementación. */
    menu_options[MENU_L_SYSTEMS].bounds = (fractus_rect_i32){0};
    menu_options[MENU_IFS].bounds = (fractus_rect_i32){0};
    menu_options[MENU_TURTLE].bounds = (fractus_rect_i32){0};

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
        if (cancelled || selected_menu == MENU_EXIT) {
            *running = 0;
        } else if (selected_menu == MENU_MANDELBROT) {
            *view = FRACTUS_APP_VIEW_MANDELBROT_MENU;
        } else if (selected_menu == MENU_JULIA) {
            *view = FRACTUS_APP_VIEW_JULIA_MENU;
        } else if (selected_menu == MENU_NEWTON) {
            *view = FRACTUS_APP_VIEW_NEWTON_MENU;
        } else if (selected_menu == MENU_BIOMORPH) {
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
        } else if (selected_menu == MENU_TREES_SHRUBS) {
            *view = FRACTUS_APP_VIEW_HONDA_MENU;
        } else if (selected_menu == MENU_FERNS) {
            *view = FRACTUS_APP_VIEW_FERN_MENU;
        } else if (selected_menu == MENU_MOUNTAINS) {
            *view = FRACTUS_APP_VIEW_MOUNTAIN_CONFIG;
        } else if (selected_menu == MENU_PLASMA) {
            *view = FRACTUS_APP_VIEW_PLASMA_MENU;
        } else if (selected_menu == MENU_ATTRACTORS_3D || selected_menu == MENU_ATTRACTORS_2D) {
            *attractor_selected_method = FRACTUS_APP_ATTRACTOR_METHOD_NONE;
            *view = selected_menu == MENU_ATTRACTORS_3D ?
                FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU : FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
        } else if (selected_menu == MENU_SIMPLE_CURVES) {
            *view = FRACTUS_APP_VIEW_CURVES_MENU;
        } else if (selected_menu == MENU_VIDEO) {
            *config_draft = *config;
            *view = FRACTUS_APP_VIEW_VIDEO_CONFIG;
        } else if (selected_menu == MENU_GRAPHIC_FORMAT) {
            *config_draft = *config;
            *view = FRACTUS_APP_VIEW_GRAPHIC_FORMAT_CONFIG;
        } else if (selected_menu == MENU_FRACTALS_CONFIG) {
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
        } else if (selected_menu == MENU_LOAD_GRAPHIC) {
            *graphic_file_count = fractus_app_list_graphic_files(platform, graphic_files, FRACTUS_APP_GRAPHIC_FILE_CAPACITY);
            *graphic_file_page = 0u;
            *view = FRACTUS_APP_VIEW_LOAD_GRAPHIC;
        } else if (selected_menu == MENU_SAVE_NEXT_GRAPHIC) {
            *save_next_graphic = 1;
            fractus_app_log("runtime: next graphic save armed");
        } else if (selected_menu == MENU_LOAD_PALETTE) {
            *palette_file_count = fractus_app_list_palette_files(platform, palette_files, FRACTUS_APP_PALETTE_FILE_CAPACITY);
            *palette_file_page = 0u;
            *view = FRACTUS_APP_VIEW_LOAD_PALETTE;
        } else if (selected_menu == MENU_SAVE_PALETTE) {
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
        } else if (selected_menu == MENU_LOAD_GRAPHIC_PALETTE) {
            *graphic_file_count = fractus_app_list_graphic_files(platform, graphic_files, FRACTUS_APP_GRAPHIC_FILE_CAPACITY);
            *graphic_file_page = 0u;
            *view = FRACTUS_APP_VIEW_LOAD_GRAPHIC_PALETTE;
        } else if (selected_menu == MENU_CHANGE_GRAPHIC_PALETTE) {
            *graphic_file_count = fractus_app_list_graphic_files(platform, graphic_files, FRACTUS_APP_GRAPHIC_FILE_CAPACITY);
            *graphic_file_page = 0u;
            *view = FRACTUS_APP_VIEW_CHANGE_GRAPHIC_PALETTE_GRAPHIC;
        } else if (selected_menu == MENU_PALETTE) {
            *view = FRACTUS_APP_VIEW_PALETTE;
        } else if (selected_menu == MENU_EDIT_PALETTE_COLOR) {
            *view = FRACTUS_APP_VIEW_PALETTE_EDIT_SELECT;
        } else if (selected_menu == MENU_COPY_PALETTE_COLOR) {
            *view = FRACTUS_APP_VIEW_PALETTE_COPY_SOURCE;
        } else if (selected_menu == MENU_GRADIENT_PALETTE) {
            *view = FRACTUS_APP_VIEW_PALETTE_GRADIENT_FIRST;
        } else if (selected_menu == MENU_RESTORE_PALETTE) {
            if (fractus_app_restore_default_palette(platform, drawing_framebuffer, config, cfg_path) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: restoring default palette failed");
            }
        } else if (selected_menu == MENU_RESTORE_FRACTALS_CONFIG) {
            /* Restore the three parameter pages without changing display or palette preferences. */
            fractus_config restored;
            if (fractus_config_init_default(&restored) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            restored.drawing_video_mode = config->drawing_video_mode;
            restored.graphic_output_format = config->graphic_output_format;
            memcpy(restored.palette, config->palette, sizeof(restored.palette));
            memcpy(restored.default_palette, config->default_palette, sizeof(restored.default_palette));
            if (cfg_path == NULL || cfg_path[0] == '\0' ||
                fractus_config_save(cfg_path, &restored) != FRACTUS_STATUS_OK) {
                (void)fractus_app_set_message(runtime_error_message, runtime_error_message_size,
                    "No se pudieron guardar los valores de fábrica en fractus.cfg.");
                *view = FRACTUS_APP_VIEW_ERROR;
                return FRACTUS_STATUS_OK;
            }
            *config = restored;
            *config_draft = restored;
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
        } else if (selected_menu == MENU_ABOUT) {
            *view = FRACTUS_APP_VIEW_ABOUT;
        }
    }

    return FRACTUS_STATUS_OK;
}
