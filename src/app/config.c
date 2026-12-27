#include "app/config.h"

#include <stdio.h>
#include <string.h>

fractus_status fractus_app_apply_config(
    fractus_framebuffer *framebuffer,
    const fractus_config *config)
{
    uint32_t i;

    if (framebuffer == NULL || config == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0u; i < FRACTUS_PALETTE_SPAN; ++i) {
        framebuffer->palette.entries[i + FRACTUS_PALETTE_OFFSET] = config->palette[i];
    }

    framebuffer->palette_dirty = 1;
    return FRACTUS_STATUS_OK;
}

void fractus_app_apply_numeric_config(
    const fractus_config *config,
    fractus_mandelbrot_params *mandelbrot_params,
    fractus_julia_params *julia_params,
    fractus_biomorph_params *biomorph_params,
    fractus_plasma_params *plasma_rectangular_params,
    fractus_plasma_circular_params *plasma_circular_params,
    fractus_plasma_params *plasma_fractint_params)
{
    if (config == NULL) {
        return;
    }

    if (mandelbrot_params != NULL) {
        mandelbrot_params->max_iterations = (config->iterations > 0)
            ? (uint32_t)config->iterations
            : mandelbrot_params->max_iterations;
        mandelbrot_params->escape_radius_squared = (config->escape_radius_squared > 0)
            ? (double)config->escape_radius_squared
            : mandelbrot_params->escape_radius_squared;
    }

    if (julia_params != NULL) {
        julia_params->max_iterations = (config->iterations > 0)
            ? (uint32_t)config->iterations
            : julia_params->max_iterations;
        julia_params->escape_radius_squared = (config->escape_radius_squared > 0)
            ? (double)config->escape_radius_squared
            : julia_params->escape_radius_squared;
    }

    if (biomorph_params != NULL) {
        biomorph_params->max_iterations = (config->biomorph_iterations > 0)
            ? (uint32_t)config->biomorph_iterations
            : biomorph_params->max_iterations;
        biomorph_params->escape_radius_squared = (config->biomorph_escape_radius_squared > 0)
            ? (double)config->biomorph_escape_radius_squared
            : biomorph_params->escape_radius_squared;
        biomorph_params->cutoff = (config->biomorph_cutoff > 0)
            ? (double)config->biomorph_cutoff
            : biomorph_params->cutoff;
    }

    if (plasma_rectangular_params != NULL) {
        plasma_rectangular_params->seed = (config->plasma_rectangular_seed > 0u)
            ? config->plasma_rectangular_seed
            : plasma_rectangular_params->seed;
        if (config->plasma_rectangular_dispersion >= 1 && config->plasma_rectangular_dispersion <= 500) {
            plasma_rectangular_params->dispersion = config->plasma_rectangular_dispersion;
        }
    }

    if (plasma_circular_params != NULL) {
        plasma_circular_params->seed = (config->plasma_circular_seed > 0u)
            ? config->plasma_circular_seed
            : plasma_circular_params->seed;
        if (config->plasma_circular_count >= 5 && config->plasma_circular_count <= 5000) {
            plasma_circular_params->circle_count = config->plasma_circular_count;
        }
        if (config->plasma_circular_radius >= 1 && config->plasma_circular_radius <= 500) {
            plasma_circular_params->max_radius = config->plasma_circular_radius;
        }
    }

    if (plasma_fractint_params != NULL) {
        plasma_fractint_params->seed = (config->plasma_fractint_seed > 0u)
            ? config->plasma_fractint_seed
            : plasma_fractint_params->seed;
        if (config->plasma_fractint_grain >= 1 && config->plasma_fractint_grain <= 50) {
            plasma_fractint_params->dispersion = config->plasma_fractint_grain;
        }
    }
}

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
    const fractus_config *config)
{
    const uint32_t mandel_iter = (config != NULL && config->iterations > 0)
        ? (uint32_t)config->iterations : 250u;
    const double mandel_escape = (config != NULL && config->escape_radius_squared > 0)
        ? (double)config->escape_radius_squared : 4.0;
    const uint32_t bio_iter = (config != NULL && config->biomorph_iterations > 0)
        ? (uint32_t)config->biomorph_iterations : 250u;
    const double bio_radius = (config != NULL && config->biomorph_escape_radius_squared > 0)
        ? (double)config->biomorph_escape_radius_squared : 100.0;
    const double bio_cutoff = (config != NULL && config->biomorph_cutoff > 0)
        ? (double)config->biomorph_cutoff : 10.0;
    const uint32_t rect_seed = (config != NULL && config->plasma_rectangular_seed > 0u)
        ? config->plasma_rectangular_seed : 1337u;
    const int32_t rect_dispersion = (config != NULL
        && config->plasma_rectangular_dispersion >= 1
        && config->plasma_rectangular_dispersion <= 500)
        ? (int32_t)config->plasma_rectangular_dispersion : 5;
    const uint32_t circ_seed = (config != NULL && config->plasma_circular_seed > 0u)
        ? config->plasma_circular_seed : 7331u;
    const int32_t circ_count = (config != NULL
        && config->plasma_circular_count >= 5
        && config->plasma_circular_count <= 5000)
        ? (int32_t)config->plasma_circular_count : 320;
    const int32_t circ_radius = (config != NULL
        && config->plasma_circular_radius >= 1
        && config->plasma_circular_radius <= 500)
        ? (int32_t)config->plasma_circular_radius : 90;
    const uint32_t fractint_seed = (config != NULL && config->plasma_fractint_seed > 0u)
        ? config->plasma_fractint_seed : 2718u;
    const int32_t fractint_grain = (config != NULL
        && config->plasma_fractint_grain >= 1
        && config->plasma_fractint_grain <= 50)
        ? (int32_t)config->plasma_fractint_grain : 2;

    if (mandelbrot_params != NULL) {
        *mandelbrot_params = (fractus_mandelbrot_params){
            -2.4,
            1.2,
            -1.2,
            1.2,
            mandel_iter,
            mandel_escape,
            0u,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN,
            FRACTUS_MANDELBROT_COLOR_ESCAPE,
            FRACTUS_HP_WINDOW_ZERO
        };
    }

    if (mandelbrot_dem_params != NULL) {
        *mandelbrot_dem_params = (fractus_mandelbrot_dem_params){
            -2.4,
            1.2,
            -1.2,
            1.2,
            mandel_iter,
            mandel_escape,
            0u,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN,
            FRACTUS_MANDELBROT_DEM_COLOR_BOUNDARY,
            FRACTUS_HP_WINDOW_ZERO
        };
    }

    if (julia_params != NULL) {
        *julia_params = (fractus_julia_params){
            -1.8,
            1.8,
            -1.2,
            1.2,
            -0.745,
            0.113,
            mandel_iter,
            mandel_escape,
            0u,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN,
            FRACTUS_JULIA_COLOR_ESCAPE,
            FRACTUS_HP_WINDOW_ZERO
        };
    }

    if (julia_dem_params != NULL) {
        *julia_dem_params = (fractus_julia_dem_params){
            -1.8,
            1.8,
            -1.2,
            1.2,
            -0.745,
            0.113,
            mandel_iter,
            mandel_escape,
            0u,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN,
            FRACTUS_JULIA_DEM_COLOR_BOUNDARY,
            FRACTUS_HP_WINDOW_ZERO
        };
    }

    if (biomorph_params != NULL) {
        *biomorph_params = (fractus_biomorph_params){
            -2.0,
            2.0,
            -1.5,
            1.5,
            -0.6,
            0.55,
            bio_iter,
            bio_radius,
            bio_cutoff,
            0u,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN,
            FRACTUS_BIOMORPH_EQ_Z2,
            FRACTUS_BIOMORPH_TRAP_RE_OR_IM,
            FRACTUS_HP_WINDOW_ZERO
        };
    }

    if (plasma_rectangular_params != NULL) {
        *plasma_rectangular_params = (fractus_plasma_params){
            rect_seed,
            rect_dispersion,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN
        };
    }

    if (plasma_circular_params != NULL) {
        *plasma_circular_params = (fractus_plasma_circular_params){
            circ_seed,
            circ_count,
            circ_radius,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN
        };
    }

    if (plasma_fractint_params != NULL) {
        *plasma_fractint_params = (fractus_plasma_params){
            fractint_seed,
            fractint_grain,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN
        };
    }

    if (lorenz_params != NULL) {
        *lorenz_params = (fractus_attractor_3d_params){
            10.0,
            28.0,
            8.0 / 3.0,
            0.01,
            10000u,
            FRACTUS_LORENZ_PROJECTION_XZ,
            0.0,
            0.0,
            0.0,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN,
            {0}, FRACTUS_FLOW_LORENZ, 0, 0, 0
        };
    }
}

void fractus_app_capture_palette_to_config(
    const fractus_framebuffer *framebuffer,
    fractus_config *config)
{
    uint32_t i;

    if (framebuffer == NULL || config == NULL || !framebuffer->initialized) {
        return;
    }

    for (i = 0u; i < FRACTUS_PALETTE_SPAN; ++i) {
        config->palette[i] = framebuffer->palette.entries[i + FRACTUS_PALETTE_OFFSET];
    }
}

fractus_status fractus_app_save_config(
    const char *path,
    const fractus_framebuffer *framebuffer,
    fractus_config *config)
{
    if (path == NULL || framebuffer == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    fractus_app_capture_palette_to_config(framebuffer, config);
    return fractus_config_save(path, config);
}

fractus_status fractus_app_persist_current_palette(
    const char *cfg_path,
    const fractus_framebuffer *framebuffer,
    fractus_config *config)
{
    if (framebuffer == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    fractus_app_capture_palette_to_config(framebuffer, config);
    if (cfg_path != NULL && cfg_path[0] != '\0') {
        return fractus_config_save(cfg_path, config);
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_app_backup_config_file(const char *path)
{
    char backup_path[520];
    size_t length;

    if (path == NULL || path[0] == '\0') {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    length = strlen(path);
    if (length + 5u > sizeof(backup_path)) {
        return FRACTUS_STATUS_ERROR;
    }

    memcpy(backup_path, path, length);
    memcpy(backup_path + length, ".bak", 5u);
    /* rename no sustituye un archivo existente en Windows. */
    (void)remove(backup_path);
    if (rename(path, backup_path) != 0) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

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
    int *config_notice)
{
    char path_buffer[512];
    fractus_status status;

    if (config_notice != NULL) {
        *config_notice = 0;
    }

    if (platform == NULL || framebuffer == NULL || mandelbrot_params == NULL ||
        julia_params == NULL || biomorph_params == NULL || config == NULL ||
        cfg_path == NULL || cfg_path_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_config_init_default(config) != FRACTUS_STATUS_OK ||
        fractus_formats_resolve_write_path(platform, "fractus.cfg", cfg_path, cfg_path_size) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    status = fractus_formats_resolve_path(platform, "fractus.cfg", path_buffer, sizeof(path_buffer));
    if (status == FRACTUS_STATUS_OK) {
        fractus_app_log(path_buffer);
        if (fractus_config_load(path_buffer, config) != FRACTUS_STATUS_OK) {
            int notice = -1;

            fractus_app_log("startup: fractus.cfg format rejected");
            if (fractus_config_init_default(config) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            if (fractus_app_backup_config_file(path_buffer) == FRACTUS_STATUS_OK) {
                notice = -2;
                if (fractus_config_save(path_buffer, config) == FRACTUS_STATUS_OK) {
                    notice = 1;
                    fractus_app_log("startup: fractus.cfg saved as .bak and recreated");
                } else {
                    fractus_app_log("startup: creating fractus.cfg failed");
                }
            } else {
                fractus_app_log("startup: renaming fractus.cfg failed");
            }
            if (config_notice != NULL) {
                *config_notice = notice;
            }
        } else {
            fractus_app_log("startup: config loaded");
        }

        if (fractus_formats_copy_path(path_buffer, cfg_path, cfg_path_size) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        fractus_app_apply_numeric_config(
            config,
            mandelbrot_params,
            julia_params,
            biomorph_params,
            plasma_rectangular_params,
            plasma_circular_params,
            plasma_fractint_params);
        return fractus_app_apply_config(framebuffer, config);
    }

    fractus_app_log("startup: fractus.cfg not found");
    fractus_app_apply_numeric_config(
        config,
        mandelbrot_params,
        julia_params,
        biomorph_params,
        plasma_rectangular_params,
        plasma_circular_params,
        plasma_fractint_params);
    return fractus_app_apply_config(framebuffer, config);
}

static const int32_t fcfg_x0 = 135;
static const int32_t fcfg_y0 = 106;
static const int32_t fcfg_plasma_y0 = 66;

static const int32_t vcfg_x0 = 160;
static const int32_t vcfg_y0 = 86;

static const int32_t gfmt_x0 = 160;
static const int32_t gfmt_y0 = 157;

#define FRACTUS_APP_STEPPER_PAIR(x0, y) \
    {FRACTUS_APP_RECT((x0) + 269, (y), (x0) + 309, (y) + 20), 8u, 0u, "-"}, \
    {FRACTUS_APP_RECT((x0) + 314, (y), (x0) + 354, (y) + 20), 8u, 0u, "+"}

void fractus_app_fill_fractals_page_buttons(
    fractus_app_menu_entry *entries,
    int32_t x0,
    int32_t y,
    int previous_enabled,
    int next_enabled)
{
    entries[0] = (fractus_app_menu_entry){FRACTUS_APP_RECT(x0 + 103, y, x0 + 178, y + 20), previous_enabled ? 5u : 8u, previous_enabled ? 15u : 7u, "Anterior"};
    entries[1] = (fractus_app_menu_entry){FRACTUS_APP_RECT(x0 + 15, y, x0 + 90, y + 20), 8u, 0u, "Guardar"};
    entries[2] = (fractus_app_menu_entry){FRACTUS_APP_RECT(x0 + 191, y, x0 + 266, y + 20), next_enabled ? 5u : 8u, next_enabled ? 15u : 7u, "Siguiente"};
    entries[3] = (fractus_app_menu_entry){FRACTUS_APP_RECT(x0 + 279, y, x0 + 354, y + 20), 0u, 15u, "Cancelar"};
}

static void fractus_app_commit_i16_field(fractus_ui_numeric_field *field, int16_t *slot)
{
    int32_t value;

    if (field->editing && fractus_ui_numeric_field_get_int(field, &value) == FRACTUS_STATUS_OK) {
        *slot = (int16_t)value;
    }
}

static void fractus_app_commit_seed_field(fractus_ui_numeric_field *field, uint32_t *slot)
{
    int32_t value;

    if (field->editing && fractus_ui_numeric_field_get_int(field, &value) == FRACTUS_STATUS_OK && value > 0) {
        *slot = (uint32_t)value;
    }
}

static uint32_t fractus_app_step_seed(uint32_t seed, int32_t delta)
{
    return (uint32_t)fractus_app_clamp_i32((int32_t)seed + delta, 1, 999999);
}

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
    const char *cfg_path)
{
    *config = *config_draft;
    fractus_app_capture_palette_to_config(palette_framebuffer, config);
    fractus_app_apply_numeric_config(
        config,
        mandelbrot_params,
        julia_params,
        biomorph_params,
        plasma_rectangular_params,
        plasma_circular_params,
        plasma_fractint_params);
    mandelbrot_dem_params->max_iterations = mandelbrot_params->max_iterations;
    mandelbrot_dem_params->escape_radius_squared = mandelbrot_params->escape_radius_squared;
    julia_dem_params->max_iterations = julia_params->max_iterations;
    julia_dem_params->escape_radius_squared = julia_params->escape_radius_squared;
    if (cfg_path != NULL && cfg_path[0] != '\0' &&
        fractus_app_save_config(cfg_path, palette_framebuffer, config) != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: saving fractus.cfg failed");
    }
}

static size_t fractus_app_build_fractals_config_entries(
    fractus_app_menu_entry *entries,
    size_t capacity)
{
    const int32_t x0 = fcfg_x0;
    const int32_t y0 = fcfg_y0;
    fractus_app_menu_entry controls[14] = {
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 48),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 74),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 128),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 154),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 180)
    };

    fractus_app_fill_fractals_page_buttons(&controls[10], x0, y0 + 236, 0, 1);
    return fractus_app_copy_control_entries(
        entries,
        capacity,
        controls,
        FRACTUS_APP_ARRAY_COUNT(controls));
}

static size_t fractus_app_build_fractals_plasma_config_entries(
    fractus_app_menu_entry *entries,
    size_t capacity)
{
    const int32_t x0 = fcfg_x0;
    const int32_t y0 = fcfg_plasma_y0;
    fractus_app_menu_entry controls[18] = {
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 48),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 74),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 128),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 154),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 208),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 234),
        FRACTUS_APP_STEPPER_PAIR(x0, y0 + 260)
    };

    fractus_app_fill_fractals_page_buttons(&controls[14], x0, y0 + 316, 1, 1);
    return fractus_app_copy_control_entries(
        entries,
        capacity,
        controls,
        FRACTUS_APP_ARRAY_COUNT(controls));
}

void fractus_app_init_fractals_default_config_fields(
    const fractus_config *config,
    fractus_ui_numeric_field *iterations_field,
    fractus_ui_numeric_field *escape_radius_field,
    fractus_ui_numeric_field *biomorph_iterations_field,
    fractus_ui_numeric_field *biomorph_radius_field,
    fractus_ui_numeric_field *biomorph_cutoff_field)
{
    const int32_t x0 = fcfg_x0;
    const int32_t y0 = fcfg_y0;

    if (config == NULL) {
        return;
    }
    if (iterations_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(iterations_field, (fractus_rect_i32){x0 + 189, y0 + 48, 73, 20}, (int32_t)config->iterations, 1, 25000);
    }
    if (escape_radius_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(escape_radius_field, (fractus_rect_i32){x0 + 189, y0 + 74, 73, 20}, (int32_t)config->escape_radius_squared, 4, 1000);
    }
    if (biomorph_iterations_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(biomorph_iterations_field, (fractus_rect_i32){x0 + 189, y0 + 128, 73, 20}, (int32_t)config->biomorph_iterations, 1, 25000);
    }
    if (biomorph_radius_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(biomorph_radius_field, (fractus_rect_i32){x0 + 189, y0 + 154, 73, 20}, (int32_t)config->biomorph_escape_radius_squared, 4, 1000);
    }
    if (biomorph_cutoff_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(biomorph_cutoff_field, (fractus_rect_i32){x0 + 189, y0 + 180, 73, 20}, (int32_t)config->biomorph_cutoff, 1, 100);
    }
}

void fractus_app_init_fractals_plasma_config_fields(
    const fractus_config *config,
    fractus_ui_numeric_field *plasma_rect_seed_field,
    fractus_ui_numeric_field *plasma_rect_dispersion_field,
    fractus_ui_numeric_field *plasma_fractint_seed_field,
    fractus_ui_numeric_field *plasma_fractint_grain_field,
    fractus_ui_numeric_field *plasma_circ_seed_field,
    fractus_ui_numeric_field *plasma_circ_count_field,
    fractus_ui_numeric_field *plasma_circ_radius_field)
{
    const int32_t x0 = fcfg_x0;
    const int32_t y0 = fcfg_plasma_y0;

    if (config == NULL) {
        return;
    }
    if (plasma_rect_seed_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(plasma_rect_seed_field, (fractus_rect_i32){x0 + 189, y0 + 48, 73, 20}, (int32_t)config->plasma_rectangular_seed, 1, 999999);
    }
    if (plasma_rect_dispersion_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(plasma_rect_dispersion_field, (fractus_rect_i32){x0 + 189, y0 + 74, 73, 20}, (int32_t)config->plasma_rectangular_dispersion, 1, 500);
    }
    if (plasma_fractint_seed_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(plasma_fractint_seed_field, (fractus_rect_i32){x0 + 189, y0 + 128, 73, 20}, (int32_t)config->plasma_fractint_seed, 1, 999999);
    }
    if (plasma_fractint_grain_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(plasma_fractint_grain_field, (fractus_rect_i32){x0 + 189, y0 + 154, 73, 20}, (int32_t)config->plasma_fractint_grain, 1, 50);
    }
    if (plasma_circ_seed_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(plasma_circ_seed_field, (fractus_rect_i32){x0 + 189, y0 + 208, 73, 20}, (int32_t)config->plasma_circular_seed, 1, 999999);
    }
    if (plasma_circ_count_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(plasma_circ_count_field, (fractus_rect_i32){x0 + 189, y0 + 234, 73, 20}, (int32_t)config->plasma_circular_count, 5, 5000);
    }
    if (plasma_circ_radius_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(plasma_circ_radius_field, (fractus_rect_i32){x0 + 189, y0 + 260, 73, 20}, (int32_t)config->plasma_circular_radius, 1, 500);
    }
}

static const char fractus_app_fractals_config_tip[] =
    "Los valores por defecto de los parámetros clave se guardan en fractus.cfg.";

typedef struct fractus_app_default_config_fields {
    fractus_ui_numeric_field *iterations;
    fractus_ui_numeric_field *escape_radius;
    fractus_ui_numeric_field *biomorph_iterations;
    fractus_ui_numeric_field *biomorph_radius;
    fractus_ui_numeric_field *biomorph_cutoff;
} fractus_app_default_config_fields;

typedef struct fractus_app_plasma_config_fields {
    fractus_ui_numeric_field *rect_seed;
    fractus_ui_numeric_field *rect_dispersion;
    fractus_ui_numeric_field *fractint_seed;
    fractus_ui_numeric_field *fractint_grain;
    fractus_ui_numeric_field *circ_seed;
    fractus_ui_numeric_field *circ_count;
    fractus_ui_numeric_field *circ_radius;
} fractus_app_plasma_config_fields;

typedef void (*fractus_app_config_commit_fn)(fractus_config *draft, void *page);
typedef void (*fractus_app_config_store_fn)(
    fractus_ui_numeric_field *field,
    fractus_config *draft,
    void *page);
typedef void (*fractus_app_config_refresh_fn)(const fractus_config *draft, void *page);

static int16_t fractus_app_step_i16(int16_t value, int32_t delta, int32_t minimum, int32_t maximum)
{
    return (int16_t)fractus_app_clamp_i32((int32_t)value + delta, minimum, maximum);
}

static void fractus_app_store_i16_field(const fractus_ui_numeric_field *field, int16_t *slot)
{
    int32_t value;

    if (fractus_ui_numeric_field_get_int(field, &value) == FRACTUS_STATUS_OK) {
        *slot = (int16_t)value;
    }
}

static void fractus_app_store_seed_field(const fractus_ui_numeric_field *field, uint32_t *slot)
{
    int32_t value;

    if (fractus_ui_numeric_field_get_int(field, &value) == FRACTUS_STATUS_OK && value > 0) {
        *slot = (uint32_t)value;
    }
}

static fractus_ui_numeric_field *fractus_app_editing_numeric_field(
    fractus_ui_numeric_field **fields,
    size_t count)
{
    size_t i;

    for (i = 0u; i < count; ++i) {
        if (fields[i]->editing) {
            return fields[i];
        }
    }
    return NULL;
}

static void fractus_app_handle_config_field_input(
    fractus_ui_context *ui,
    const fractus_font_library *fonts,
    fractus_config *draft,
    fractus_ui_numeric_field **field_list,
    size_t field_count,
    fractus_app_config_commit_fn commit_editing,
    fractus_app_config_store_fn store_accepted,
    fractus_app_config_refresh_fn refresh,
    void *page,
    int *skip_mouse_input)
{
    size_t i;

    /* El soltar confirma el texto en curso antes del menú, para que Guardar lo incluya. */
    if (ui->release_pending && ui->release_event.buttons.left) {
        fractus_ui_numeric_field *clicked_field = NULL;

        for (i = 0u; i < field_count; ++i) {
            if (fractus_ui_point_in_rect(ui->release_event.position, field_list[i]->bounds)) {
                clicked_field = field_list[i];
                break;
            }
        }
        commit_editing(draft, page);
        refresh(draft, page);
        if (clicked_field != NULL && !clicked_field->editing) {
            (void)fractus_ui_numeric_field_begin_edit(clicked_field);
        }
    }

    {
        fractus_ui_numeric_field *active_field = fractus_app_editing_numeric_field(field_list, field_count);

        if (active_field != NULL) {
            int edit_accepted = 0;
            int edit_cancelled = 0;

            if (fractus_ui_numeric_field_handle_input(active_field, ui, fonts, &edit_accepted, &edit_cancelled) == FRACTUS_STATUS_OK) {
                if (edit_accepted) {
                    store_accepted(active_field, draft, page);
                    refresh(draft, page);
                } else if (edit_cancelled) {
                    refresh(draft, page);
                }
            }
            *skip_mouse_input = 1;
        }
    }
}

static void fractus_app_refresh_default_page(const fractus_config *draft, void *page)
{
    fractus_app_default_config_fields *fields = page;

    fractus_app_init_fractals_default_config_fields(
        draft,
        fields->iterations,
        fields->escape_radius,
        fields->biomorph_iterations,
        fields->biomorph_radius,
        fields->biomorph_cutoff);
}

static void fractus_app_commit_default_page(fractus_config *draft, void *page)
{
    fractus_app_default_config_fields *fields = page;

    fractus_app_commit_i16_field(fields->iterations, &draft->iterations);
    fractus_app_commit_i16_field(fields->escape_radius, &draft->escape_radius_squared);
    fractus_app_commit_i16_field(fields->biomorph_iterations, &draft->biomorph_iterations);
    fractus_app_commit_i16_field(fields->biomorph_radius, &draft->biomorph_escape_radius_squared);
    fractus_app_commit_i16_field(fields->biomorph_cutoff, &draft->biomorph_cutoff);
}

static void fractus_app_store_default_page(
    fractus_ui_numeric_field *field,
    fractus_config *draft,
    void *page)
{
    fractus_app_default_config_fields *fields = page;

    if (field == fields->iterations) {
        fractus_app_store_i16_field(field, &draft->iterations);
    } else if (field == fields->escape_radius) {
        fractus_app_store_i16_field(field, &draft->escape_radius_squared);
    } else if (field == fields->biomorph_iterations) {
        fractus_app_store_i16_field(field, &draft->biomorph_iterations);
    } else if (field == fields->biomorph_radius) {
        fractus_app_store_i16_field(field, &draft->biomorph_escape_radius_squared);
    } else if (field == fields->biomorph_cutoff) {
        fractus_app_store_i16_field(field, &draft->biomorph_cutoff);
    }
}

static int fractus_app_step_default_config(fractus_config *draft, int action)
{
    switch (action) {
    case FRACTUS_APP_FRACTALS_CONFIG_ITER_DEC:
        draft->iterations = fractus_app_step_i16(draft->iterations, -5, 1, 25000);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_ITER_INC:
        draft->iterations = fractus_app_step_i16(draft->iterations, 5, 1, 25000);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_ESCAPE_DEC:
        draft->escape_radius_squared = fractus_app_step_i16(draft->escape_radius_squared, -2, 4, 1000);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_ESCAPE_INC:
        draft->escape_radius_squared = fractus_app_step_i16(draft->escape_radius_squared, 2, 4, 1000);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_BIO_ITER_DEC:
        draft->biomorph_iterations = fractus_app_step_i16(draft->biomorph_iterations, -5, 1, 25000);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_BIO_ITER_INC:
        draft->biomorph_iterations = fractus_app_step_i16(draft->biomorph_iterations, 5, 1, 25000);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_BIO_RADIUS_DEC:
        draft->biomorph_escape_radius_squared = fractus_app_step_i16(draft->biomorph_escape_radius_squared, -2, 4, 1000);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_BIO_RADIUS_INC:
        draft->biomorph_escape_radius_squared = fractus_app_step_i16(draft->biomorph_escape_radius_squared, 2, 4, 1000);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_BIO_CUTOFF_DEC:
        draft->biomorph_cutoff = fractus_app_step_i16(draft->biomorph_cutoff, -1, 1, 100);
        return 1;
    case FRACTUS_APP_FRACTALS_CONFIG_BIO_CUTOFF_INC:
        draft->biomorph_cutoff = fractus_app_step_i16(draft->biomorph_cutoff, 1, 1, 100);
        return 1;
    default:
        return 0;
    }
}

static void fractus_app_refresh_plasma_page(const fractus_config *draft, void *page)
{
    fractus_app_plasma_config_fields *fields = page;

    fractus_app_init_fractals_plasma_config_fields(
        draft,
        fields->rect_seed,
        fields->rect_dispersion,
        fields->fractint_seed,
        fields->fractint_grain,
        fields->circ_seed,
        fields->circ_count,
        fields->circ_radius);
}

static void fractus_app_commit_plasma_page(fractus_config *draft, void *page)
{
    fractus_app_plasma_config_fields *fields = page;

    fractus_app_commit_seed_field(fields->rect_seed, &draft->plasma_rectangular_seed);
    fractus_app_commit_i16_field(fields->rect_dispersion, &draft->plasma_rectangular_dispersion);
    fractus_app_commit_seed_field(fields->fractint_seed, &draft->plasma_fractint_seed);
    fractus_app_commit_i16_field(fields->fractint_grain, &draft->plasma_fractint_grain);
    fractus_app_commit_seed_field(fields->circ_seed, &draft->plasma_circular_seed);
    fractus_app_commit_i16_field(fields->circ_count, &draft->plasma_circular_count);
    fractus_app_commit_i16_field(fields->circ_radius, &draft->plasma_circular_radius);
}

static void fractus_app_store_plasma_page(
    fractus_ui_numeric_field *field,
    fractus_config *draft,
    void *page)
{
    fractus_app_plasma_config_fields *fields = page;

    if (field == fields->rect_seed) {
        fractus_app_store_seed_field(field, &draft->plasma_rectangular_seed);
    } else if (field == fields->rect_dispersion) {
        fractus_app_store_i16_field(field, &draft->plasma_rectangular_dispersion);
    } else if (field == fields->fractint_seed) {
        fractus_app_store_seed_field(field, &draft->plasma_fractint_seed);
    } else if (field == fields->fractint_grain) {
        fractus_app_store_i16_field(field, &draft->plasma_fractint_grain);
    } else if (field == fields->circ_seed) {
        fractus_app_store_seed_field(field, &draft->plasma_circular_seed);
    } else if (field == fields->circ_count) {
        fractus_app_store_i16_field(field, &draft->plasma_circular_count);
    } else if (field == fields->circ_radius) {
        fractus_app_store_i16_field(field, &draft->plasma_circular_radius);
    }
}

static int fractus_app_step_plasma_config(fractus_config *draft, int action)
{
    switch (action) {
    case FRACTUS_APP_FRACTALS_PLASMA_RECT_SEED_DEC:
        draft->plasma_rectangular_seed = fractus_app_step_seed(draft->plasma_rectangular_seed, -1);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_RECT_SEED_INC:
        draft->plasma_rectangular_seed = fractus_app_step_seed(draft->plasma_rectangular_seed, 1);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_RECT_DISP_DEC:
        draft->plasma_rectangular_dispersion = fractus_app_step_i16(draft->plasma_rectangular_dispersion, -5, 1, 500);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_RECT_DISP_INC:
        draft->plasma_rectangular_dispersion = fractus_app_step_i16(draft->plasma_rectangular_dispersion, 5, 1, 500);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_FRACTINT_SEED_DEC:
        draft->plasma_fractint_seed = fractus_app_step_seed(draft->plasma_fractint_seed, -1);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_FRACTINT_SEED_INC:
        draft->plasma_fractint_seed = fractus_app_step_seed(draft->plasma_fractint_seed, 1);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_FRACTINT_GRAIN_DEC:
        draft->plasma_fractint_grain = fractus_app_step_i16(draft->plasma_fractint_grain, -1, 1, 50);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_FRACTINT_GRAIN_INC:
        draft->plasma_fractint_grain = fractus_app_step_i16(draft->plasma_fractint_grain, 1, 1, 50);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_CIRC_SEED_DEC:
        draft->plasma_circular_seed = fractus_app_step_seed(draft->plasma_circular_seed, -1);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_CIRC_SEED_INC:
        draft->plasma_circular_seed = fractus_app_step_seed(draft->plasma_circular_seed, 1);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_CIRC_COUNT_DEC:
        draft->plasma_circular_count = fractus_app_step_i16(draft->plasma_circular_count, -5, 5, 5000);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_CIRC_COUNT_INC:
        draft->plasma_circular_count = fractus_app_step_i16(draft->plasma_circular_count, 5, 5, 5000);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_CIRC_RADIUS_DEC:
        draft->plasma_circular_radius = fractus_app_step_i16(draft->plasma_circular_radius, -5, 1, 500);
        return 1;
    case FRACTUS_APP_FRACTALS_PLASMA_CIRC_RADIUS_INC:
        draft->plasma_circular_radius = fractus_app_step_i16(draft->plasma_circular_radius, 5, 1, 500);
        return 1;
    default:
        return 0;
    }
}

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
    fractus_app_view *view)
{
    const int32_t x0 = fcfg_x0;
    const int32_t y0 = fcfg_y0;
    fractus_app_default_config_fields page;
    fractus_ui_numeric_field *field_list[5];
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    size_t dialog_entry_count;
    int selected_menu = -1;
    int cancelled = 0;
    int skip_mouse_input = 0;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL ||
        config == NULL || config_draft == NULL ||
        mandelbrot_params == NULL || mandelbrot_dem_params == NULL ||
        julia_params == NULL || julia_dem_params == NULL ||
        biomorph_params == NULL || plasma_rectangular_params == NULL ||
        plasma_circular_params == NULL || plasma_fractint_params == NULL ||
        iterations_field == NULL || escape_radius_field == NULL ||
        biomorph_iterations_field == NULL || biomorph_radius_field == NULL ||
        biomorph_cutoff_field == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    page.iterations = iterations_field;
    page.escape_radius = escape_radius_field;
    page.biomorph_iterations = biomorph_iterations_field;
    page.biomorph_radius = biomorph_radius_field;
    page.biomorph_cutoff = biomorph_cutoff_field;
    field_list[0] = page.iterations;
    field_list[1] = page.escape_radius;
    field_list[2] = page.biomorph_iterations;
    field_list[3] = page.biomorph_radius;
    field_list[4] = page.biomorph_cutoff;
    if (fractus_app_editing_numeric_field(field_list, FRACTUS_APP_ARRAY_COUNT(field_list)) == NULL) {
        fractus_app_refresh_default_page(config_draft, &page);
    }

    dialog_entry_count = fractus_app_build_fractals_config_entries(dialog_entries, FRACTUS_APP_ARRAY_COUNT(dialog_entries));
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);

    if (fractus_app_render_main_menu(framebuffer, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, x0, y0, x0 + 369, y0 + 266) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, x0 + 185, y0 + 4, 15u, "Parámetros de conjuntos fractales (1/5)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 32, x0 + 364, y0 + 104, 8u, 0u, "Mandelbrot y Julia") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 112, x0 + 364, y0 + 210, 8u, 0u, "Biomorfos de Pickover") != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 53, 0u, "Iteraciones máximas (1-25000)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, iterations_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 79, 0u, "Radio de escape al cuadrado (4-1000)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, escape_radius_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 133, 0u, "Iteraciones máximas (1-25000)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, biomorph_iterations_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 159, 0u, "Radio de escape al cuadrado (4-1000)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, biomorph_radius_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 185, 0u, "Umbral de escape (1-100)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, biomorph_cutoff_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 185, y0 + 218, 0u, fractus_app_fractals_config_tip) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(
            framebuffer,
            fonts,
            dialog_entries,
            dialog_entry_count,
            fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    fractus_app_handle_config_field_input(
        ui,
        fonts,
        config_draft,
        field_list,
        FRACTUS_APP_ARRAY_COUNT(field_list),
        fractus_app_commit_default_page,
        fractus_app_store_default_page,
        fractus_app_refresh_default_page,
        &page,
        &skip_mouse_input);

    if (!skip_mouse_input && fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == FRACTUS_APP_FRACTALS_CONFIG_CANCEL) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == FRACTUS_APP_FRACTALS_CONFIG_SAVE) {
            fractus_app_save_fractals_default_config(
                config,
                config_draft,
                palette_framebuffer,
                mandelbrot_params,
                mandelbrot_dem_params,
                julia_params,
                julia_dem_params,
                biomorph_params,
                plasma_rectangular_params,
                plasma_circular_params,
                plasma_fractint_params,
                cfg_path);
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == FRACTUS_APP_FRACTALS_CONFIG_NEXT) {
            *view = FRACTUS_APP_VIEW_FRACTALS_PLASMA_CONFIG;
        } else if (fractus_app_step_default_config(config_draft, selected_menu)) {
            fractus_app_refresh_default_page(config_draft, &page);
        }
    }

    return FRACTUS_STATUS_OK;
}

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
    fractus_app_view *view)
{
    const int32_t x0 = fcfg_x0;
    const int32_t y0 = fcfg_plasma_y0;
    fractus_app_plasma_config_fields page;
    fractus_ui_numeric_field *field_list[7];
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    size_t dialog_entry_count;
    int selected_menu = -1;
    int cancelled = 0;
    int skip_mouse_input = 0;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL ||
        config == NULL || config_draft == NULL ||
        mandelbrot_params == NULL || mandelbrot_dem_params == NULL ||
        julia_params == NULL || julia_dem_params == NULL ||
        biomorph_params == NULL || plasma_rectangular_params == NULL ||
        plasma_circular_params == NULL || plasma_fractint_params == NULL ||
        plasma_rect_seed_field == NULL || plasma_rect_dispersion_field == NULL ||
        plasma_fractint_seed_field == NULL || plasma_fractint_grain_field == NULL ||
        plasma_circ_seed_field == NULL || plasma_circ_count_field == NULL ||
        plasma_circ_radius_field == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    page.rect_seed = plasma_rect_seed_field;
    page.rect_dispersion = plasma_rect_dispersion_field;
    page.fractint_seed = plasma_fractint_seed_field;
    page.fractint_grain = plasma_fractint_grain_field;
    page.circ_seed = plasma_circ_seed_field;
    page.circ_count = plasma_circ_count_field;
    page.circ_radius = plasma_circ_radius_field;
    field_list[0] = page.rect_seed;
    field_list[1] = page.rect_dispersion;
    field_list[2] = page.fractint_seed;
    field_list[3] = page.fractint_grain;
    field_list[4] = page.circ_seed;
    field_list[5] = page.circ_count;
    field_list[6] = page.circ_radius;
    if (fractus_app_editing_numeric_field(field_list, FRACTUS_APP_ARRAY_COUNT(field_list)) == NULL) {
        fractus_app_refresh_plasma_page(config_draft, &page);
    }

    dialog_entry_count = fractus_app_build_fractals_plasma_config_entries(dialog_entries, FRACTUS_APP_ARRAY_COUNT(dialog_entries));
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);

    if (fractus_app_render_main_menu(framebuffer, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, x0, y0, x0 + 369, y0 + 346) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, x0 + 185, y0 + 4, 15u, "Parámetros de conjuntos fractales (2/5)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 32, x0 + 364, y0 + 104, 8u, 0u, "Parámetros del plasma de punto medio") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 112, x0 + 364, y0 + 184, 8u, 0u, "Parámetros del plasma de Brent Mulvey") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 192, x0 + 364, y0 + 290, 8u, 0u, "Parámetros del plasma senoidal") != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 53, 0u, "Semilla (1-999999)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, plasma_rect_seed_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 79, 0u, "Índice de dispersión (1-500)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, plasma_rect_dispersion_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 133, 0u, "Semilla (1-999999)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, plasma_fractint_seed_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 159, 0u, "Grano (1-50)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, plasma_fractint_grain_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 213, 0u, "Semilla (1-999999)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, plasma_circ_seed_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 239, 0u, "Número de círculos (5-5000)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, plasma_circ_count_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 265, 0u, "Radio máximo (1-500)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, plasma_circ_radius_field) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 185, y0 + 298, 0u, fractus_app_fractals_config_tip) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(
            framebuffer,
            fonts,
            dialog_entries,
            dialog_entry_count,
            fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    fractus_app_handle_config_field_input(
        ui,
        fonts,
        config_draft,
        field_list,
        FRACTUS_APP_ARRAY_COUNT(field_list),
        fractus_app_commit_plasma_page,
        fractus_app_store_plasma_page,
        fractus_app_refresh_plasma_page,
        &page,
        &skip_mouse_input);

    if (!skip_mouse_input && fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == FRACTUS_APP_FRACTALS_PLASMA_CANCEL) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == FRACTUS_APP_FRACTALS_PLASMA_SAVE) {
            fractus_app_save_fractals_default_config(
                config,
                config_draft,
                palette_framebuffer,
                mandelbrot_params,
                mandelbrot_dem_params,
                julia_params,
                julia_dem_params,
                biomorph_params,
                plasma_rectangular_params,
                plasma_circular_params,
                plasma_fractint_params,
                cfg_path);
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == FRACTUS_APP_FRACTALS_PLASMA_PREVIOUS) {
            *view = FRACTUS_APP_VIEW_FRACTALS_DEFAULT_CONFIG;
        } else if (selected_menu == FRACTUS_APP_FRACTALS_PLASMA_NEXT) {
            *view = FRACTUS_APP_VIEW_FRACTALS_ANIMATION_CONFIG;
        } else if (fractus_app_step_plasma_config(config_draft, selected_menu)) {
            fractus_app_refresh_plasma_page(config_draft, &page);
        }
    }

    return FRACTUS_STATUS_OK;
}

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
    fractus_app_view *view)
{
    const int32_t x0 = vcfg_x0;
    const int32_t y0 = vcfg_y0;
    static const uint8_t video_mode_order[FRACTUS_DRAWING_VIDEO_MODE_COUNT] = {
        FRACTUS_DRAWING_VIDEO_MODE_WINDOW_640X480,
        FRACTUS_DRAWING_VIDEO_MODE_WINDOW_800X600,
        FRACTUS_DRAWING_VIDEO_MODE_WINDOW_1024X768,
        FRACTUS_DRAWING_VIDEO_MODE_WINDOW_1280X960,
        FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1280X720,
        FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1440X900,
        FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1920X1080,
        FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1920X1200,
        FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2560X1440,
        FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2880X1800,
        FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_3840X2160
    };
    const fractus_app_menu_entry dialog_entries[] = {
        {FRACTUS_APP_RECT(x0 + 15, y0 + 46, x0 + 300, y0 + 61), 8u, 0u, "Ventana 640x480"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 64, x0 + 300, y0 + 79), 8u, 0u, "Ventana 800x600"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 82, x0 + 300, y0 + 97), 8u, 0u, "Ventana 1024x768"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 100, x0 + 300, y0 + 115), 8u, 0u, "Ventana 1280x960 (Quad VGA)"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 118, x0 + 300, y0 + 133), 8u, 0u, "Pantalla completa 1280x720 (HD, 16:9)"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 136, x0 + 300, y0 + 151), 8u, 0u, "Pantalla completa 1440x900 (WXGA+, 16:10)"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 154, x0 + 300, y0 + 169), 8u, 0u, "Pantalla completa 1920x1080 (Full HD, 16:9)"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 172, x0 + 300, y0 + 187), 8u, 0u, "Pantalla completa 1920x1200 (WUXGA, 16:10)"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 190, x0 + 300, y0 + 205), 8u, 0u, "Pantalla completa 2560x1440 (Quad HD, 16:9)"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 208, x0 + 300, y0 + 223), 8u, 0u, "Pantalla completa 2880x1800 (WQXGA+, 16:10)"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 226, x0 + 300, y0 + 241), 8u, 0u, "Pantalla completa 3840x2160 (4K / Quad Full HD, 16:9)"},
        {FRACTUS_APP_RECT(x0 + 50, y0 + 277, x0 + 150, y0 + 297), 8u, 0u, "Guardar"},
        {FRACTUS_APP_RECT(x0 + 170, y0 + 277, x0 + 270, y0 + 297), 0u, 15u, "Cancelar"}
    };
    fractus_ui_menu_option dialog_options[FRACTUS_APP_ARRAY_COUNT(dialog_entries)];
    fractus_ui_radio_option video_options[FRACTUS_DRAWING_VIDEO_MODE_COUNT];
    size_t i;
    size_t dialog_entry_count = FRACTUS_APP_ARRAY_COUNT(dialog_entries);
    const int save_button = (int)FRACTUS_DRAWING_VIDEO_MODE_COUNT;
    const int cancel_button = (int)FRACTUS_DRAWING_VIDEO_MODE_COUNT + 1;
    int active_index;
    int selected_menu = -1;
    int cancelled = 0;
    int selected_visual = 0;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL ||
        config == NULL || config_draft == NULL ||
        mandelbrot_params == NULL || julia_params == NULL ||
        biomorph_params == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    active_index = fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count);

    for (i = 0u; i < FRACTUS_DRAWING_VIDEO_MODE_COUNT; ++i) {
        video_options[i].bounds = dialog_entries[i].bounds;
        video_options[i].label = dialog_entries[i].label;
        if (video_mode_order[i] == config_draft->drawing_video_mode) {
            selected_visual = (int)i;
        }
    }

    /* 1. Contenedor exterior */
    if (fractus_app_render_main_menu(framebuffer, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, x0, y0, x0 + 319, y0 + 307) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, x0 + 160, y0 + 4, 15u, "Resolución de los dibujos") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 32, x0 + 314, y0 + 251, 8u, 0u, "Modo de vídeo") != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 2. Textos y controles */
    if (fractus_ui_draw_radio_list(
            framebuffer,
            fonts,
            video_options,
            FRACTUS_DRAWING_VIDEO_MODE_COUNT,
            selected_visual,
            (active_index >= 0 && active_index < (int)FRACTUS_DRAWING_VIDEO_MODE_COUNT) ? active_index : -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 160, y0 + 259, 0u, "La resolución elegida se guardará en fractus.cfg.") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(
            framebuffer,
            fonts,
            &dialog_entries[save_button],
            2u,
            (active_index >= save_button) ? active_index - save_button : -1) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana */

    /* 4. Raton y acciones de botones (logica de guardado unificada) */
    if (fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == cancel_button) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == save_button) {
            *config = *config_draft;
            fractus_app_capture_palette_to_config(palette_framebuffer, config);
            if (cfg_path != NULL && cfg_path[0] != '\0' &&
                fractus_app_save_config(cfg_path, palette_framebuffer, config) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: saving fractus.cfg failed");
            }
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu >= 0 && selected_menu < (int)FRACTUS_DRAWING_VIDEO_MODE_COUNT) {
            config_draft->drawing_video_mode = video_mode_order[selected_menu];
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_graphic_format_config_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_config *config,
    fractus_config *config_draft,
    const char *cfg_path,
    fractus_app_view *view)
{
    const int32_t x0 = gfmt_x0;
    const int32_t y0 = gfmt_y0;
    const fractus_app_menu_entry dialog_entries[] = {
        {FRACTUS_APP_RECT(x0 + 15, y0 + 48, x0 + 304, y0 + 63), 8u, 0u, "DRSG (legacy)"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 66, x0 + 304, y0 + 81), 8u, 0u, "PNG"},
        {FRACTUS_APP_RECT(x0 + 15, y0 + 84, x0 + 304, y0 + 99), 8u, 0u, "BMP"},
        {FRACTUS_APP_RECT(x0 + 50, y0 + 135, x0 + 150, y0 + 155), 8u, 0u, "Guardar"},
        {FRACTUS_APP_RECT(x0 + 170, y0 + 135, x0 + 270, y0 + 155), 0u, 15u, "Cancelar"}
    };
    fractus_ui_menu_option dialog_options[FRACTUS_APP_ARRAY_COUNT(dialog_entries)];
    fractus_ui_radio_option format_options[3];
    size_t i;
    size_t dialog_entry_count = FRACTUS_APP_ARRAY_COUNT(dialog_entries);
    const int save_button = 3;
    const int cancel_button = 4;
    int active_index;
    int selected_menu = -1;
    int cancelled = 0;
    int selected_format;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL ||
        config == NULL || config_draft == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    active_index = fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count);
    selected_format = (int)fractus_graphic_output_format_normalize(config_draft->graphic_output_format);

    for (i = 0u; i < 3u; ++i) {
        format_options[i].bounds = dialog_entries[i].bounds;
        format_options[i].label = dialog_entries[i].label;
    }

    if (fractus_app_render_main_menu(framebuffer, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, x0, y0, x0 + 319, y0 + 165) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, x0 + 160, y0 + 4, 15u, "Formato de los dibujos") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 32, x0 + 314, y0 + 109, 8u, 0u, "Formato de salida") != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_ui_draw_radio_list(
            framebuffer,
            fonts,
            format_options,
            3u,
            selected_format,
            (active_index >= 0 && active_index < 3) ? active_index : -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 160, y0 + 117, 0u, "El formato elegido se guardará en fractus.cfg.") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(
            framebuffer,
            fonts,
            &dialog_entries[save_button],
            2u,
            (active_index >= save_button) ? active_index - save_button : -1) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == cancel_button) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == save_button) {
            *config = *config_draft;
            fractus_app_capture_palette_to_config(palette_framebuffer, config);
            if (cfg_path != NULL && cfg_path[0] != '\0' &&
                fractus_app_save_config(cfg_path, palette_framebuffer, config) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: saving fractus.cfg failed");
            }
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu >= 0 && selected_menu < 3) {
            config_draft->graphic_output_format = (uint8_t)selected_menu;
        }
    }

    return FRACTUS_STATUS_OK;
}
