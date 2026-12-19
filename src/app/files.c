#include "app/display.h"
#include "app/files.h"
#include "app/config.h"
#include "io/formats.h"

#include <stdio.h>
#include <string.h>

fractus_status fractus_app_resolve_numbered_write_path(
    const fractus_platform_context *platform,
    const char *directory_name,
    const char *extension,
    char *buffer,
    size_t buffer_size)
{
    char directory_path[512];
    char file_name[32];
    char candidate_path[512];
    uint32_t index;

    if (platform == NULL || directory_name == NULL || extension == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_formats_resolve_directory(platform, directory_name, directory_path, sizeof(directory_path)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    for (index = 1u; index <= FRACTUS_APP_NUMBERED_FILE_LIMIT; ++index) {
        int written = snprintf(file_name, sizeof(file_name), "fractus%04u%s", (unsigned)index, extension);
        if (written < 0 || (size_t)written >= sizeof(file_name)) {
            return FRACTUS_STATUS_ERROR;
        }

        if (fractus_formats_join_directory_path(
                directory_path,
                file_name,
                '/',
                candidate_path,
                sizeof(candidate_path)) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }

        if (!fractus_formats_file_exists(candidate_path)) {
            return fractus_formats_copy_path(candidate_path, buffer, buffer_size);
        }
    }

    return FRACTUS_STATUS_UNSUPPORTED;
}

static fractus_status resolve_drawing_path(
    const fractus_platform_context *platform, const char *chosen, char *buffer, size_t buffer_size)
{
    /* A recording owns its number even before FFmpeg closes the MP4. */
    static const char *extensions[] = {".drsg", ".png", ".bmp", ".mp4", ".mp4.part", ".json"};
    char directory_path[512];
    uint32_t index;

    if (platform == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_formats_resolve_directory(platform, "dibujos", directory_path, sizeof(directory_path)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    for (index = 1u; index <= FRACTUS_APP_NUMBERED_FILE_LIMIT; ++index) {
        int taken = 0;
        int have_chosen = 0;
        char chosen_path[512];
        size_t ext_index;

        chosen_path[0] = '\0';
        for (ext_index = 0u; ext_index < FRACTUS_APP_ARRAY_COUNT(extensions); ++ext_index) {
            char file_name[32];
            char candidate_path[512];
            int written = snprintf(file_name, sizeof(file_name), "fractus%04u%s", (unsigned)index, extensions[ext_index]);

            if (written < 0 || (size_t)written >= sizeof(file_name)) {
                return FRACTUS_STATUS_ERROR;
            }
            if (fractus_formats_join_directory_path(
                    directory_path,
                    file_name,
                    '/',
                    candidate_path,
                    sizeof(candidate_path)) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            if (strcmp(extensions[ext_index], chosen) == 0) {
                if (fractus_formats_copy_path(candidate_path, chosen_path, sizeof(chosen_path)) != FRACTUS_STATUS_OK) {
                    return FRACTUS_STATUS_ERROR;
                }
                have_chosen = 1;
            }
            if (fractus_formats_file_exists(candidate_path)) {
                taken = 1;
            }
        }

        if (!taken) {
            if (!have_chosen) {
                return FRACTUS_STATUS_ERROR;
            }
            return fractus_formats_copy_path(chosen_path, buffer, buffer_size);
        }
    }

    return FRACTUS_STATUS_UNSUPPORTED;
}

fractus_status fractus_app_resolve_graphic_write_path(
    const fractus_platform_context *platform, uint8_t graphic_output_format, char *buffer, size_t buffer_size)
{
    return resolve_drawing_path(platform, fractus_graphic_output_extension(graphic_output_format), buffer, buffer_size);
}

fractus_status fractus_app_resolve_video_write_path(
    const fractus_platform_context *platform, char *buffer, size_t buffer_size)
{
    return resolve_drawing_path(platform, ".mp4", buffer, buffer_size);
}

fractus_status fractus_app_load_palette_into_state(
    const char *palette_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path)
{
    fractus_palette palette;

    if (palette_path == NULL || framebuffer == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_drsp_load(palette_path, &palette) != FRACTUS_STATUS_OK ||
        fractus_app_apply_palette(framebuffer, &palette) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_app_persist_current_palette(cfg_path, framebuffer, config);
}

fractus_status fractus_app_load_graphic_palette_into_state(
    const char *graphic_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path)
{
    fractus_indexed_image image;
    fractus_palette palette;
    uint16_t video_mode;
    fractus_status status;

    if (graphic_path == NULL || framebuffer == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    memset(&image, 0, sizeof(image));
    status = fractus_indexed_graphic_load(graphic_path, &image, &palette, &video_mode);
    if (status != FRACTUS_STATUS_OK) {
        return status;
    }

    fractus_indexed_image_shutdown(&image);
    if (fractus_app_apply_palette(framebuffer, &palette) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_app_persist_current_palette(cfg_path, framebuffer, config);
}

fractus_status fractus_app_restore_default_palette(
    const fractus_platform_context *platform,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path)
{
    uint32_t i;
    const fractus_color_rgba8 *canonical;
    (void)platform;

    if (framebuffer == NULL || config == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    canonical = fractus_default_palette();
    for (i = 0u; i < FRACTUS_PALETTE_SPAN; ++i) {
        framebuffer->palette.entries[i + FRACTUS_PALETTE_OFFSET] = canonical[i];
        config->default_palette[i] = canonical[i];
    }
    framebuffer->palette_dirty = 1;

    return fractus_app_persist_current_palette(cfg_path, framebuffer, config);
}

fractus_status fractus_app_save_current_palette_file(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path)
{
    char palette_path[512];

    if (platform == NULL || framebuffer == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_app_resolve_numbered_write_path(platform, "paletas", ".drsp", palette_path, sizeof(palette_path)) != FRACTUS_STATUS_OK) {
        fractus_app_log("palette: could not resolve a free numbered .drsp write path");
        return FRACTUS_STATUS_UNSUPPORTED;
    }

    fractus_app_log(palette_path);
    if (fractus_drsp_save(palette_path, &framebuffer->palette) != FRACTUS_STATUS_OK) {
        fractus_app_log("palette: saving numbered .drsp failed");
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_app_persist_current_palette(cfg_path, framebuffer, config);
}

fractus_status fractus_app_load_graphic_into_state_ex(
    const char *graphic_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path,
    fractus_graphic_metadata *out_metadata,
    int *out_has_metadata)
{
    fractus_indexed_image image;
    fractus_palette palette;
    uint16_t video_mode;
    fractus_status status;

    if (graphic_path == NULL || framebuffer == NULL || config == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (out_has_metadata != NULL) {
        *out_has_metadata = 0;
    }

    memset(&image, 0, sizeof(image));
    status = fractus_indexed_graphic_load(graphic_path, &image, &palette, &video_mode);
    if (status != FRACTUS_STATUS_OK) {
        return status;
    }

    if (framebuffer->size.width != image.size.width || framebuffer->size.height != image.size.height) {
        fractus_framebuffer_shutdown(framebuffer);
        if (fractus_framebuffer_init(framebuffer, image.size) != FRACTUS_STATUS_OK) {
            fractus_indexed_image_shutdown(&image);
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (fractus_app_apply_palette(framebuffer, &palette) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_clear(framebuffer, 0u) != FRACTUS_STATUS_OK ||
        fractus_graphics_blit(framebuffer, (fractus_point_i32){0, 0}, &image) != FRACTUS_STATUS_OK) {
        fractus_indexed_image_shutdown(&image);
        return FRACTUS_STATUS_ERROR;
    }

    fractus_indexed_image_shutdown(&image);
    (void)cfg_path;

    if (out_metadata != NULL && out_has_metadata != NULL) {
        char json_path[512];
        char *dot;
        if (fractus_formats_copy_path(graphic_path, json_path, sizeof(json_path)) == FRACTUS_STATUS_OK) {
            dot = strrchr(json_path, '.');
            if (dot != NULL) {
                (void)snprintf(dot, sizeof(json_path) - (size_t)(dot - json_path), ".json");
            } else {
                (void)strncat(json_path, ".json", sizeof(json_path) - strlen(json_path) - 1);
            }
            if (fractus_graphic_metadata_load_json(json_path, out_metadata) == FRACTUS_STATUS_OK) {
                *out_has_metadata = 1;
            }
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_load_graphic_into_state(
    const char *graphic_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path)
{
    return fractus_app_load_graphic_into_state_ex(graphic_path, framebuffer, config, cfg_path, NULL, NULL);
}

fractus_status fractus_app_change_graphic_palette_into_state(
    const fractus_platform_context *platform,
    const char *graphic_path,
    const char *palette_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path)
{
    fractus_indexed_image image;
    fractus_palette loaded_graphic_palette;
    fractus_palette new_palette;
    uint16_t video_mode;
    char output_path[512];
    fractus_status status;

    if (platform == NULL || graphic_path == NULL || palette_path == NULL ||
        framebuffer == NULL || config == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    memset(&image, 0, sizeof(image));
    status = fractus_indexed_graphic_load(graphic_path, &image, &loaded_graphic_palette, &video_mode);
    if (status != FRACTUS_STATUS_OK) {
        return status;
    }

    status = fractus_drsp_load(palette_path, &new_palette);
    if (status != FRACTUS_STATUS_OK) {
        fractus_indexed_image_shutdown(&image);
        return status;
    }

    status = fractus_app_resolve_graphic_write_path(
        platform,
        config->graphic_output_format,
        output_path,
        sizeof(output_path));
    if (status != FRACTUS_STATUS_OK) {
        fractus_indexed_image_shutdown(&image);
        return status;
    }

    fractus_app_log(output_path);
    status = fractus_indexed_graphic_save(output_path, &image, &new_palette, config->graphic_output_format);
    if (status != FRACTUS_STATUS_OK) {
        fractus_indexed_image_shutdown(&image);
        if (status == FRACTUS_STATUS_UNSUPPORTED) {
            fractus_app_log("graphic: drawing size has no .drsg video mode");
            return FRACTUS_STATUS_ERROR;
        }
        return status;
    }

    if (framebuffer->size.width != image.size.width || framebuffer->size.height != image.size.height) {
        fractus_framebuffer_shutdown(framebuffer);
        if (fractus_framebuffer_init(framebuffer, image.size) != FRACTUS_STATUS_OK) {
            fractus_indexed_image_shutdown(&image);
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (fractus_app_apply_palette(framebuffer, &new_palette) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_clear(framebuffer, 0u) != FRACTUS_STATUS_OK ||
        fractus_graphics_blit(framebuffer, (fractus_point_i32){0, 0}, &image) != FRACTUS_STATUS_OK) {
        fractus_indexed_image_shutdown(&image);
        return FRACTUS_STATUS_ERROR;
    }

    fractus_indexed_image_shutdown(&image);
    return fractus_app_persist_current_palette(cfg_path, framebuffer, config);
}

fractus_status fractus_app_save_current_graphic_file_ex(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    const fractus_graphic_metadata *metadata,
    char *out_saved_name,
    size_t out_saved_name_size,
    uint8_t graphic_output_format)
{
    fractus_indexed_image image;
    char graphic_path[512];
    char json_path[512];
    char *dot;
    fractus_status status;

    if (platform == NULL || framebuffer == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    memset(&image, 0, sizeof(image));
    if (fractus_app_resolve_graphic_write_path(platform, graphic_output_format, graphic_path, sizeof(graphic_path)) != FRACTUS_STATUS_OK) {
        fractus_app_log("graphic: could not resolve a free numbered drawing path");
        return FRACTUS_STATUS_UNSUPPORTED;
    }

    if (out_saved_name != NULL && out_saved_name_size > 0u) {
        const char *slash1 = strrchr(graphic_path, '/');
        const char *slash2 = strrchr(graphic_path, '\\');
        const char *base = graphic_path;
        if (slash1 != NULL && slash1 + 1 > base) {
            base = slash1 + 1;
        }
        if (slash2 != NULL && slash2 + 1 > base) {
            base = slash2 + 1;
        }
        (void)snprintf(out_saved_name, out_saved_name_size, "%s", base);
    }

    if (fractus_graphics_capture_region(
            framebuffer,
            (fractus_rect_i32){0, 0, (int32_t)framebuffer->size.width, (int32_t)framebuffer->size.height},
            &image) != FRACTUS_STATUS_OK) {
        fractus_app_log("graphic: capture failed");
        return FRACTUS_STATUS_ERROR;
    }

    fractus_app_log(graphic_path);
    status = fractus_indexed_graphic_save(graphic_path, &image, &framebuffer->palette, graphic_output_format);
    fractus_indexed_image_shutdown(&image);
    if (status != FRACTUS_STATUS_OK) {
        if (status == FRACTUS_STATUS_UNSUPPORTED) {
            fractus_app_log("graphic: drawing size has no .drsg video mode");
            return FRACTUS_STATUS_ERROR;
        }
        fractus_app_log("graphic: saving numbered drawing failed");
        return status;
    }

    if (fractus_formats_copy_path(graphic_path, json_path, sizeof(json_path)) == FRACTUS_STATUS_OK) {
        dot = strrchr(json_path, '.');
        if (dot != NULL) {
            (void)snprintf(dot, sizeof(json_path) - (size_t)(dot - json_path), ".json");
        } else {
            (void)strncat(json_path, ".json", sizeof(json_path) - strlen(json_path) - 1);
        }

        if (metadata != NULL) {
            if (fractus_graphic_metadata_save_json(json_path, metadata) != FRACTUS_STATUS_OK) {
                fractus_app_log("graphic: saving companion .json metadata failed");
            }
        } else {
            fractus_graphic_metadata fallback;
            memset(&fallback, 0, sizeof(fallback));
            fallback.kind = FRACTUS_GRAPHIC_KIND_UNKNOWN;
            fallback.width = framebuffer->size.width;
            fallback.height = framebuffer->size.height;
            if (fractus_graphic_metadata_save_json(json_path, &fallback) != FRACTUS_STATUS_OK) {
                fractus_app_log("graphic: saving companion .json metadata failed");
            }
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_save_next_graphic_if_requested_ex(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    const fractus_graphic_metadata *metadata,
    int *save_next_graphic,
    char *error_message,
    size_t error_message_size,
    char *out_saved_name,
    size_t out_saved_name_size,
    uint8_t graphic_output_format)
{
    fractus_status status;

    if (save_next_graphic == NULL || *save_next_graphic == 0) {
        return FRACTUS_STATUS_OK;
    }

    *save_next_graphic = 0;
    status = fractus_app_save_current_graphic_file_ex(
        platform,
        framebuffer,
        metadata,
        out_saved_name,
        out_saved_name_size,
        graphic_output_format);
    if (status != FRACTUS_STATUS_OK) {
        fractus_app_log("runtime: saving next graphic failed");
        (void)fractus_app_set_message(
            error_message,
            error_message_size,
            (status == FRACTUS_STATUS_UNSUPPORTED)
                ? "No hay nombres libres de fractus0001 a fractus9999."
                : "No se ha podido grabar el dibujo.");
    }

    return FRACTUS_STATUS_OK;
}
