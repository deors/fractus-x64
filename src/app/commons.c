#include "app/commons.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

void fractus_app_set_button(
    fractus_app_menu_entry *entry,
    int32_t x1,
    int32_t y1,
    int32_t x2,
    int32_t y2,
    uint8_t fill_color,
    uint8_t text_color,
    const char *label)
{
    if (entry == NULL) {
        return;
    }

    entry->bounds.x = x1;
    entry->bounds.y = y1;
    entry->bounds.width = x2 - x1 + 1;
    entry->bounds.height = y2 - y1 + 1;
    entry->fill_color = fill_color;
    entry->text_color = text_color;
    entry->label = label;
}

int32_t fractus_app_clamp_i32(int32_t value, int32_t minimum, int32_t maximum)
{
    if (value < minimum) {
        return minimum;
    }

    if (value > maximum) {
        return maximum;
    }

    return value;
}

fractus_color_rgba8 fractus_app_rgb8(uint8_t r, uint8_t g, uint8_t b)
{
    fractus_color_rgba8 color;

    color.r = r;
    color.g = g;
    color.b = b;
    color.a = 255u;
    return color;
}

fractus_color_rgba8 fractus_app_channel_color(int32_t r, int32_t g, int32_t b)
{
    return fractus_app_rgb8(
        (uint8_t)fractus_app_clamp_i32(r, 0, 255),
        (uint8_t)fractus_app_clamp_i32(g, 0, 255),
        (uint8_t)fractus_app_clamp_i32(b, 0, 255));
}

static const int32_t color_x0 = 135;
static const int32_t color_y0 = 146;

void fractus_app_init_palette_color_fields(
    fractus_ui_numeric_field *red_field,
    fractus_ui_numeric_field *green_field,
    fractus_ui_numeric_field *blue_field,
    fractus_color_rgba8 color)
{
    const int32_t x0 = color_x0;
    const int32_t y0 = color_y0;
    if (red_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(red_field, (fractus_rect_i32){x0 + 60, y0 + 48, 58, 20}, (int32_t)color.r, 0, 255);
    }
    if (green_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(green_field, (fractus_rect_i32){x0 + 60, y0 + 74, 58, 20}, (int32_t)color.g, 0, 255);
    }
    if (blue_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(blue_field, (fractus_rect_i32){x0 + 60, y0 + 100, 58, 20}, (int32_t)color.b, 0, 255);
    }
}

double fractus_app_clamp_f64(double value, double minimum, double maximum)
{
    if (value < minimum) {
        return minimum;
    }

    if (value > maximum) {
        return maximum;
    }

    return value;
}

void fractus_app_log(const char *message)
{
    FILE *file;

    if (message == NULL) {
        return;
    }

    file = fopen("fractus-x64.log", "ab");
    if (file == NULL) {
        return;
    }

    fwrite(message, strlen(message), 1u, file);
    fwrite("\r\n", 2u, 1u, file);
    fclose(file);
}

fractus_status fractus_app_set_message(
    char *destination,
    size_t destination_size,
    const char *message)
{
    if (destination == NULL || destination_size == 0u || message == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    return fractus_formats_copy_path(message, destination, destination_size);
}

int fractus_app_view_is_generated_drawing(fractus_app_view view)
{
    return view == FRACTUS_APP_VIEW_MANDELBROT ||
           view == FRACTUS_APP_VIEW_MANDELBROT_DEM ||
           view == FRACTUS_APP_VIEW_JULIA ||
           view == FRACTUS_APP_VIEW_JULIA_DEM ||
           view == FRACTUS_APP_VIEW_BIOMORPH ||
           view == FRACTUS_APP_VIEW_PLASMA_RECTANGULAR ||
           view == FRACTUS_APP_VIEW_PLASMA_FRACTINT ||
           view == FRACTUS_APP_VIEW_PLASMA_CIRCULAR ||
           view == FRACTUS_APP_VIEW_LORENZ;
}

int fractus_app_view_supports_zone_selection(fractus_app_view view)
{
    return view == FRACTUS_APP_VIEW_MANDELBROT ||
           view == FRACTUS_APP_VIEW_MANDELBROT_DEM ||
           view == FRACTUS_APP_VIEW_JULIA ||
           view == FRACTUS_APP_VIEW_JULIA_DEM ||
           view == FRACTUS_APP_VIEW_BIOMORPH;
}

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

fractus_status fractus_app_resolve_graphic_write_path(
    const fractus_platform_context *platform,
    uint8_t graphic_output_format,
    char *buffer,
    size_t buffer_size)
{
    static const char *extensions[3] = {".drsg", ".png", ".bmp"};
    char directory_path[512];
    const char *chosen;
    uint32_t index;

    if (platform == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    chosen = fractus_graphic_output_extension(graphic_output_format);
    if (fractus_formats_resolve_directory(platform, "dibujos", directory_path, sizeof(directory_path)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    for (index = 1u; index <= FRACTUS_APP_NUMBERED_FILE_LIMIT; ++index) {
        int taken = 0;
        int have_chosen = 0;
        char chosen_path[512];
        size_t ext_index;

        chosen_path[0] = '\0';
        for (ext_index = 0u; ext_index < 3u; ++ext_index) {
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

fractus_status fractus_app_apply_palette(
    fractus_framebuffer *framebuffer,
    const fractus_palette *palette)
{
    if (framebuffer == NULL || palette == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    framebuffer->palette = *palette;
    framebuffer->palette_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_sync_framebuffer_palette(
    fractus_framebuffer *target,
    const fractus_framebuffer *source)
{
    if (target == NULL || source == NULL || !target->initialized || !source->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (memcmp(&target->palette, &source->palette, sizeof(target->palette)) != 0) {
        target->palette = source->palette;
        target->palette_dirty = 1;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_resolve_drawing_video_mode(
    const fractus_config *config,
    fractus_size_u32 *size,
    int *fullscreen)
{
    if (config == NULL || size == NULL || fullscreen == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    *fullscreen = 0;
    switch (config->drawing_video_mode) {
    case FRACTUS_DRAWING_VIDEO_MODE_WINDOW_800X600:
        *size = (fractus_size_u32){800u, 600u};
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_WINDOW_1024X768:
        *size = (fractus_size_u32){1024u, 768u};
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_WINDOW_1280X960:
        *size = (fractus_size_u32){1280u, 960u};
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1280X720:
        *size = (fractus_size_u32){1280u, 720u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1920X1080:
        *size = (fractus_size_u32){1920u, 1080u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2560X1440:
        *size = (fractus_size_u32){2560u, 1440u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_3840X2160:
        *size = (fractus_size_u32){3840u, 2160u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1440X900:
        *size = (fractus_size_u32){1440u, 900u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1920X1200:
        *size = (fractus_size_u32){1920u, 1200u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2880X1800:
        *size = (fractus_size_u32){2880u, 1800u};
        *fullscreen = 1;
        break;
    case FRACTUS_DRAWING_VIDEO_MODE_WINDOW_640X480:
    default:
        *size = (fractus_size_u32){640u, 480u};
        break;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_resize_drawing_framebuffer(
    fractus_framebuffer *framebuffer,
    const fractus_framebuffer *palette_source,
    fractus_size_u32 size)
{
    fractus_palette palette;

    if (framebuffer == NULL || palette_source == NULL ||
        !framebuffer->initialized || !palette_source->initialized ||
        size.width == 0u || size.height == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (framebuffer->size.width == size.width && framebuffer->size.height == size.height) {
        return FRACTUS_STATUS_OK;
    }

    palette = palette_source->palette;
    fractus_framebuffer_shutdown(framebuffer);
    if (fractus_framebuffer_init(framebuffer, size) != FRACTUS_STATUS_OK ||
        fractus_app_apply_palette(framebuffer, &palette) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_ensure_drawing_framebuffer_size(
    const fractus_config *config,
    fractus_framebuffer *framebuffer,
    const fractus_framebuffer *palette_source)
{
    fractus_size_u32 size;
    int fullscreen;

    if (config == NULL || framebuffer == NULL || palette_source == NULL ||
        !framebuffer->initialized || !palette_source->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_app_resolve_drawing_video_mode(config, &size, &fullscreen) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_app_resize_drawing_framebuffer(framebuffer, palette_source, size);
}

fractus_status fractus_app_configure_platform_for_present(
    fractus_platform_context *platform,
    const fractus_config *config,
    int drawing)
{
    fractus_size_u32 size;
    int fullscreen;

    if (platform == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (drawing) {
        if (fractus_app_resolve_drawing_video_mode(config, &size, &fullscreen) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        return fractus_platform_set_video_mode(
            platform,
            size,
            fullscreen,
            FRACTUS_PLATFORM_WINDOW_FIT_CONTENT);
    }

    size = platform->config.logical_size;
    return fractus_platform_set_video_mode(
        platform,
        size,
        0,
        FRACTUS_PLATFORM_WINDOW_FIT_INTEGER);
}

void fractus_app_build_options_from_entries(
    fractus_ui_menu_option *options,
    const fractus_app_menu_entry *entries,
    size_t entry_count)
{
    size_t i;

    if (options == NULL || entries == NULL) {
        return;
    }

    for (i = 0u; i < entry_count; ++i) {
        options[i].bounds = entries[i].bounds;
    }
}

size_t fractus_app_copy_control_entries(
    fractus_app_menu_entry *entries,
    size_t capacity,
    const fractus_app_menu_entry *controls,
    size_t control_count)
{
    if (entries == NULL || controls == NULL || capacity < control_count) {
        return 0u;
    }

    memcpy(entries, controls, control_count * sizeof(*entries));
    return control_count;
}

fractus_status fractus_app_copy_framebuffer_for_overlay(
    fractus_framebuffer *target,
    const fractus_framebuffer *source)
{
    size_t pixel_count;

    if (target == NULL || source == NULL || !source->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (!target->initialized ||
        target->size.width != source->size.width ||
        target->size.height != source->size.height) {
        if (target->initialized) {
            fractus_framebuffer_shutdown(target);
        }
        if (fractus_framebuffer_init(target, source->size) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    pixel_count = (size_t)source->size.width * (size_t)source->size.height;
    memcpy(target->index_pixels, source->index_pixels, pixel_count);
    target->palette = source->palette;
    target->pixels_dirty = 1;
    target->palette_dirty = 1;
    target->chrome_overlay = 0;
    return FRACTUS_STATUS_OK;
}

static uint32_t fractus_app_drawing_text_scale(uint32_t height)
{
    if (height >= 2000u) {
        return 4u;
    }
    if (height >= 1200u) {
        return 3u;
    }
    if (height >= 720u) {
        return 2u;
    }
    return 1u;
}

static void fractus_app_format_zoom(double zoom, char *buffer, size_t buffer_size)
{
    if (buffer == NULL || buffer_size == 0u) {
        return;
    }

    if (zoom >= 1000000.0 || (zoom > 0.0 && zoom < 0.01)) {
        (void)snprintf(buffer, buffer_size, "Zoom %.6gx", zoom);
    } else {
        (void)snprintf(buffer, buffer_size, "Zoom %.2fx", zoom);
    }
}

fractus_status fractus_app_draw_drawing_hud(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_app_drawing_hud *hud)
{
    char line_one[192];
    char line_two[192];
    char zoom_text[48];
    char render_text[32];
    char fps_text[24];
    char index_text[48];
    uint32_t scale;
    int32_t text_height;
    int32_t pad;
    int32_t gap;
    int32_t bar_height;
    int32_t line_step;
    int32_t swatch;
    fractus_font_kind font;

    if (framebuffer == NULL || fonts == NULL || hud == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (framebuffer->size.height < 32u || framebuffer->size.width < 64u) {
        return FRACTUS_STATUS_OK;
    }

    scale = fractus_app_drawing_text_scale(framebuffer->size.height);
    font = (framebuffer->size.width <= 1024u) ? FRACTUS_FONT_SMALL : FRACTUS_FONT_ARIAL;
    if (fractus_font_measure_text(fonts, font, "X", NULL, &text_height) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    text_height *= (int32_t)scale;
    pad = (int32_t)(6u * scale);
    gap = (int32_t)(3u * scale);
    line_step = text_height + gap;
    bar_height = pad + line_step + text_height + pad;
    if (bar_height < 24) {
        bar_height = 24;
    }
    if ((uint32_t)bar_height >= framebuffer->size.height) {
        return FRACTUS_STATUS_OK;
    }

    if (hud->has_plane_point && hud->plane_x_text[0] != '\0' && hud->plane_y_text[0] != '\0') {
        (void)snprintf(line_one, sizeof(line_one), "X %s   Y %s", hud->plane_x_text, hud->plane_y_text);
    } else if (hud->has_plane_point) {
        (void)snprintf(line_one, sizeof(line_one), "X %.12g   Y %.12g", hud->plane_x, hud->plane_y);
    } else {
        (void)snprintf(line_one, sizeof(line_one), "X --   Y --");
    }

    if (hud->has_zoom && hud->zoom > 0.0) {
        fractus_app_format_zoom(hud->zoom, zoom_text, sizeof(zoom_text));
    } else {
        (void)snprintf(zoom_text, sizeof(zoom_text), "Zoom --");
    }

    if (hud->has_render_time) {
        (void)snprintf(render_text, sizeof(render_text), "Calculo %u ms", (unsigned)hud->render_ms);
    } else {
        (void)snprintf(render_text, sizeof(render_text), "Calculo --");
    }

    if (hud->fps > 0.0) {
        (void)snprintf(fps_text, sizeof(fps_text), "%.0f fps", hud->fps);
    } else {
        (void)snprintf(fps_text, sizeof(fps_text), "-- fps");
    }

    if (hud->has_color) {
        (void)snprintf(
            index_text,
            sizeof(index_text),
            "Indice %u  RGB %u %u %u",
            (unsigned)hud->color_index,
            (unsigned)hud->color_r,
            (unsigned)hud->color_g,
            (unsigned)hud->color_b);
    } else {
        (void)snprintf(index_text, sizeof(index_text), "Indice --");
    }

    (void)snprintf(
        line_two,
        sizeof(line_two),
        "%s   %s   %s   %s",
        zoom_text,
        render_text,
        fps_text,
        index_text);

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){0, 0, (int32_t)framebuffer->size.width, bar_height},
            7u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, 0, 0, (int32_t)framebuffer->size.width - 1, 0, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(
            framebuffer,
            0,
            bar_height - 1,
            (int32_t)framebuffer->size.width - 1,
            bar_height - 1,
            0u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    {
        uint32_t line_scale = scale;
        int32_t line_width = 0;
        int32_t line_limit = (int32_t)framebuffer->size.width - pad * 2;

        if (fractus_font_measure_text(fonts, font, line_one, &line_width, NULL) == FRACTUS_STATUS_OK) {
            while (line_scale > 1u && line_width * (int32_t)line_scale > line_limit) {
                line_scale -= 1u;
            }
        }
        if (fractus_font_draw_text_scaled(
                framebuffer, fonts, font, pad, pad, 15u, line_one, line_scale) != FRACTUS_STATUS_OK ||
            fractus_font_draw_text_scaled(
                framebuffer, fonts, font, pad, pad + line_step, 15u, line_two, scale) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (hud->has_color) {
        swatch = text_height;
        if (swatch < (int32_t)(8u * scale)) {
            swatch = (int32_t)(8u * scale);
        }
        if (swatch + pad * 2 < (int32_t)framebuffer->size.width && swatch + pad * 2 < bar_height) {
            int32_t swatch_x = (int32_t)framebuffer->size.width - swatch - pad;
            int32_t swatch_y = (bar_height - swatch) / 2;
            fractus_color_rgba8 swatch_color = fractus_app_rgb8(hud->color_r, hud->color_g, hud->color_b);
            if (fractus_graphics_fill_rect_rgba(
                    framebuffer,
                    (fractus_rect_i32){swatch_x, swatch_y, swatch, swatch},
                    swatch_color) != FRACTUS_STATUS_OK ||
                fractus_graphics_rect(
                    framebuffer,
                    (fractus_rect_i32){swatch_x, swatch_y, swatch, swatch},
                    15u) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_draw_render_progress(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    uint32_t percent)
{
    char text[48];
    uint32_t scale;
    int32_t text_width;
    int32_t text_height;
    int32_t pad;
    int32_t gap;
    int32_t panel_width;
    int32_t panel_height;
    int32_t panel_x;
    int32_t panel_y;
    int32_t track_width;
    int32_t track_height;
    int32_t fill_width;
    fractus_font_kind font;

    if (framebuffer == NULL || fonts == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }
    if (framebuffer->size.width < 64u || framebuffer->size.height < 48u) {
        return FRACTUS_STATUS_OK;
    }
    if (percent > 100u) {
        percent = 100u;
    }

    scale = fractus_app_drawing_text_scale(framebuffer->size.height);
    font = (framebuffer->size.width <= 1024u) ? FRACTUS_FONT_SMALL : FRACTUS_FONT_ARIAL;
    (void)snprintf(text, sizeof(text), "Calculando %u%%  ESC: parar", (unsigned)percent);
    if (fractus_font_measure_text(fonts, font, text, &text_width, &text_height) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    text_width *= (int32_t)scale;
    text_height *= (int32_t)scale;
    pad = (int32_t)(6u * scale);
    gap = (int32_t)(4u * scale);
    track_height = (int32_t)(6u * scale);
    if (track_height < 4) {
        track_height = 4;
    }
    panel_width = text_width + pad * 2;
    if (panel_width < (int32_t)(120u * scale)) {
        panel_width = (int32_t)(120u * scale);
    }
    if (panel_width > (int32_t)framebuffer->size.width - pad * 2) {
        panel_width = (int32_t)framebuffer->size.width - pad * 2;
    }
    if (panel_width < 16) {
        return FRACTUS_STATUS_OK;
    }
    panel_height = pad + text_height + gap + track_height + pad;
    if (panel_height >= (int32_t)framebuffer->size.height) {
        return FRACTUS_STATUS_OK;
    }

    panel_x = ((int32_t)framebuffer->size.width - panel_width) / 2;
    panel_y = (int32_t)framebuffer->size.height - panel_height - pad;
    if (panel_y < 0) {
        panel_y = 0;
    }
    track_width = panel_width - pad * 2;
    fill_width = (int32_t)(((int64_t)track_width * (int64_t)percent) / 100);
    if (fill_width < 0) {
        fill_width = 0;
    }
    if (fill_width > track_width) {
        fill_width = track_width;
    }

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){panel_x, panel_y, panel_width, panel_height},
            7u) != FRACTUS_STATUS_OK ||
        fractus_graphics_rect(
            framebuffer,
            (fractus_rect_i32){panel_x, panel_y, panel_width, panel_height},
            15u) != FRACTUS_STATUS_OK ||
        fractus_font_draw_text_scaled(
            framebuffer,
            fonts,
            font,
            panel_x + pad,
            panel_y + pad,
            15u,
            text,
            scale) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){panel_x + pad, panel_y + pad + text_height + gap, track_width, track_height},
            0u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fill_width > 0 &&
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){panel_x + pad, panel_y + pad + text_height + gap, fill_width, track_height},
            15u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

static int32_t fractus_app_drawing_footer_height(int32_t text_height, uint32_t scale, int line_count)
{
    int32_t scaled_text;
    int32_t gap;
    int32_t height;

    if (text_height <= 0) {
        text_height = 14;
    }
    if (line_count < 1) {
        line_count = 1;
    }

    scaled_text = text_height * (int32_t)scale;
    gap = (int32_t)(4u * scale);
    height = scaled_text * line_count + gap * (line_count - 1) + (int32_t)(12u * scale);
    if (height < 24) {
        height = 24;
    }

    return height;
}

fractus_status fractus_app_draw_drawing_footer(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *text)
{
    uint32_t scale;
    int32_t text_height;
    int32_t footer_height;
    int32_t footer_y;
    int32_t text_y;
    int32_t line_width[2];
    int32_t scaled_text;
    int32_t gap;
    int32_t block_height;
    int line_count;
    int line;
    char lines[2][256];
    const char *split;

    if (framebuffer == NULL || fonts == NULL || text == NULL || framebuffer->size.height < 24u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    split = strchr(text, '\n');
    if (split != NULL) {
        size_t length = (size_t)(split - text);

        if (length >= sizeof(lines[0])) {
            length = sizeof(lines[0]) - 1u;
        }
        memcpy(lines[0], text, length);
        lines[0][length] = '\0';
        snprintf(lines[1], sizeof(lines[1]), "%s", split + 1);
        line_count = 2;
    } else {
        snprintf(lines[0], sizeof(lines[0]), "%s", text);
        lines[1][0] = '\0';
        line_count = 1;
    }

    text_height = 0;
    line_width[0] = 0;
    line_width[1] = 0;
    if (fractus_font_measure_text(fonts, FRACTUS_FONT_ARIAL, lines[0], &line_width[0], &text_height) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    if (line_count == 2) {
        int32_t second_height = 0;

        if (fractus_font_measure_text(fonts, FRACTUS_FONT_ARIAL, lines[1], &line_width[1], &second_height) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        if (second_height > text_height) {
            text_height = second_height;
        }
    }

    scale = fractus_app_drawing_text_scale(framebuffer->size.height);
    footer_height = fractus_app_drawing_footer_height(text_height, scale, line_count);
    if ((uint32_t)footer_height > framebuffer->size.height) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    scaled_text = text_height * (int32_t)scale;
    gap = (int32_t)(4u * scale);
    block_height = scaled_text * line_count + gap * (line_count - 1);
    footer_y = (int32_t)framebuffer->size.height - footer_height;
    text_y = footer_y + (footer_height - block_height) / 2;
    if (text_y < footer_y) {
        text_y = footer_y;
    }

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){0, footer_y, (int32_t)framebuffer->size.width, footer_height},
            7u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    for (line = 0; line < line_count; ++line) {
        int32_t text_x = ((int32_t)framebuffer->size.width - line_width[line] * (int32_t)scale) / 2;

        if (text_x < 0) {
            text_x = 0;
        }
        if (fractus_font_draw_text_scaled(
                framebuffer,
                fonts,
                FRACTUS_FONT_ARIAL,
                text_x,
                text_y + line * (scaled_text + gap),
                15u,
                lines[line],
                scale) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_draw_drawing_footer_ex(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *default_text,
    const char *saved_filename,
    int allow_selection)
{
    char footer_buf[256];
    const char *text = default_text;

    if (saved_filename != NULL && saved_filename[0] != '\0') {
        if (allow_selection) {
            (void)snprintf(footer_buf, sizeof(footer_buf), "Grabado %s - ESC: menú - G: grabar - S: sel. zona - derecho: desplazar\nrueda: zoom - Z/X: avanzar/retroceder nivel zoom - M: metadatos - F/Del: flujo paleta - +/-: velocidad flujo - I: información", saved_filename);
        } else {
            (void)snprintf(footer_buf, sizeof(footer_buf), "Grabado %s - ESC o botón derecho: menú - G: grabar - M: metadatos\nF/Del: flujo paleta - +/-: velocidad flujo - I: información", saved_filename);
        }
        text = footer_buf;
    }

    return fractus_app_draw_drawing_footer(framebuffer, fonts, text);
}

fractus_status fractus_app_draw_save_feedback(
    fractus_framebuffer *framebuffer,
    uint32_t frame)
{
    int32_t h;
    int32_t w;
    const int32_t total_frames = 8;
    int32_t step;
    int32_t y0, y1;

    if (framebuffer == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    h = (int32_t)framebuffer->size.height;
    w = (int32_t)framebuffer->size.width;

    if (frame > (uint32_t)total_frames) {
        frame = (uint32_t)total_frames;
    }

    step = total_frames - (int32_t)frame;
    y0 = (step * h) / total_frames;
    y1 = ((step + 1) * h) / total_frames;

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){0, y0, w, y1 - y0},
            15u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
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

    if (fractus_platform_get_output_size(platform, &output_size) != FRACTUS_STATUS_OK ||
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

fractus_status fractus_app_draw_graphic_metadata_panel(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_graphic_metadata *metadata,
    int above_footer)
{
    char title[128];
    char lines[10][128];
    size_t line_count = 0u;
    int32_t max_text_width = 0;
    int32_t title_width = 0;
    int32_t text_height = 0;
    int32_t panel_width;
    int32_t panel_height;
    int32_t panel_x;
    int32_t panel_y;
    int32_t line_y;
    size_t i;

    if (framebuffer == NULL || fonts == NULL || metadata == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    title[0] = '\0';
    switch (metadata->kind) {
    case FRACTUS_GRAPHIC_KIND_MANDELBROT:
        (void)snprintf(title, sizeof(title), "Conjunto de Mandelbrot");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.mandelbrot.xmin, metadata->params.mandelbrot.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.mandelbrot.ymin, metadata->params.mandelbrot.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u", (unsigned)metadata->params.mandelbrot.max_iterations);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Radio escape: %.4g", metadata->params.mandelbrot.escape_radius_squared);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Modo color: %s",
            (metadata->params.mandelbrot.color_mode == FRACTUS_MANDELBROT_COLOR_SMOOTH) ? "Suave" : "Escape");
        break;

    case FRACTUS_GRAPHIC_KIND_MANDELBROT_DEM:
        (void)snprintf(title, sizeof(title), "Mandelbrot (DEM)");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.mandelbrot_dem.xmin, metadata->params.mandelbrot_dem.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.mandelbrot_dem.ymin, metadata->params.mandelbrot_dem.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u", (unsigned)metadata->params.mandelbrot_dem.max_iterations);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Radio escape: %.4g", metadata->params.mandelbrot_dem.escape_radius_squared);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Modo color: %s",
            (metadata->params.mandelbrot_dem.color_mode == FRACTUS_MANDELBROT_DEM_COLOR_GRADIENT) ? "Gradiente" : "Frontera");
        break;

    case FRACTUS_GRAPHIC_KIND_JULIA:
        (void)snprintf(title, sizeof(title), "Conjunto de Gaston Julia");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.julia.xmin, metadata->params.julia.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.julia.ymin, metadata->params.julia.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "C: %.6g %c %.6g i",
            metadata->params.julia.constant_real,
            (metadata->params.julia.constant_imag >= 0.0) ? '+' : '-',
            fabs(metadata->params.julia.constant_imag));
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u", (unsigned)metadata->params.julia.max_iterations);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Radio escape: %.4g", metadata->params.julia.escape_radius_squared);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Modo color: %s",
            (metadata->params.julia.color_mode == FRACTUS_JULIA_COLOR_SMOOTH) ? "Suave" : "Escape");
        break;

    case FRACTUS_GRAPHIC_KIND_JULIA_DEM:
        (void)snprintf(title, sizeof(title), "Julia (DEM)");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.julia_dem.xmin, metadata->params.julia_dem.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.julia_dem.ymin, metadata->params.julia_dem.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "C: %.6g %c %.6g i",
            metadata->params.julia_dem.constant_real,
            (metadata->params.julia_dem.constant_imag >= 0.0) ? '+' : '-',
            fabs(metadata->params.julia_dem.constant_imag));
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u", (unsigned)metadata->params.julia_dem.max_iterations);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Radio escape: %.4g", metadata->params.julia_dem.escape_radius_squared);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Modo color: %s",
            (metadata->params.julia_dem.color_mode == FRACTUS_JULIA_DEM_COLOR_GRADIENT) ? "Gradiente" : "Frontera");
        break;

    case FRACTUS_GRAPHIC_KIND_BIOMORPH:
        (void)snprintf(title, sizeof(title), "Biomorfo de Pickover");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.biomorph.xmin, metadata->params.biomorph.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.biomorph.ymin, metadata->params.biomorph.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "C: %.6g %c %.6g i",
            metadata->params.biomorph.constant_real,
            (metadata->params.biomorph.constant_imag >= 0.0) ? '+' : '-',
            fabs(metadata->params.biomorph.constant_imag));
        {
            const char *eq_name = "z^2+c";
            const char *trap_name = "Re OR Im";
            switch (metadata->params.biomorph.equation) {
            case FRACTUS_BIOMORPH_EQ_Z2: eq_name = "z^2+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z3: eq_name = "z^3+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z4: eq_name = "z^4+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z5: eq_name = "z^5+c"; break;
            case FRACTUS_BIOMORPH_EQ_SIN_Z: eq_name = "sin(z)+c"; break;
            case FRACTUS_BIOMORPH_EQ_EXP_Z: eq_name = "exp(z)+c"; break;
            }
            switch (metadata->params.biomorph.trap_mode) {
            case FRACTUS_BIOMORPH_TRAP_RE_OR_IM: trap_name = "Re OR Im"; break;
            case FRACTUS_BIOMORPH_TRAP_RE_AND_IM: trap_name = "Re AND Im"; break;
            case FRACTUS_BIOMORPH_TRAP_SOLO_RE: trap_name = "Solo Re"; break;
            case FRACTUS_BIOMORPH_TRAP_SOLO_IM: trap_name = "Solo Im"; break;
            }
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Ecuacion: %s | Modo: %s", eq_name, trap_name);
        }
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u | Cutoff: %.4g",
            (unsigned)metadata->params.biomorph.max_iterations, metadata->params.biomorph.cutoff);
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_RECTANGULAR:
        (void)snprintf(title, sizeof(title), "Punto medio");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Semilla: %u", (unsigned)metadata->params.plasma_rectangular.seed);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Dispersion: %d", (int)metadata->params.plasma_rectangular.dispersion);
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_FRACTINT:
        (void)snprintf(title, sizeof(title), "Brent Mulvey");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Semilla: %u", (unsigned)metadata->params.plasma_fractint.seed);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Grano: %d", (int)metadata->params.plasma_fractint.dispersion);
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_CIRCULAR:
        (void)snprintf(title, sizeof(title), "Senoidal");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Semilla: %u", (unsigned)metadata->params.plasma_circular.seed);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Circulos: %d | Radio max: %d",
            (int)metadata->params.plasma_circular.circle_count, (int)metadata->params.plasma_circular.max_radius);
        break;

    case FRACTUS_GRAPHIC_KIND_LORENZ:
        (void)snprintf(title, sizeof(title), "Atractor de Lorenz (3D)");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Sigma: %.4g | Rho: %.4g | Beta: %.4g",
            metadata->params.lorenz.sigma, metadata->params.lorenz.rho, metadata->params.lorenz.beta);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "dt: %.4g | Iteraciones: %u",
            metadata->params.lorenz.dt, (unsigned)metadata->params.lorenz.iterations);
        {
            const char *proj_name = "Plano X-Z";
            switch (metadata->params.lorenz.projection) {
            case FRACTUS_LORENZ_PROJECTION_XZ: proj_name = "Plano X-Z"; break;
            case FRACTUS_LORENZ_PROJECTION_XY: proj_name = "Plano X-Y"; break;
            case FRACTUS_LORENZ_PROJECTION_YZ: proj_name = "Plano Y-Z"; break;
            case FRACTUS_LORENZ_PROJECTION_CUSTOM: proj_name = "Rotacion libre 3D"; break;
            }
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Proyeccion: %s", proj_name);
        }
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Rotacion: X=%.1f\370 Y=%.1f\370 Z=%.1f\370",
            metadata->params.lorenz.rot_x, metadata->params.lorenz.rot_y, metadata->params.lorenz.rot_z);
        break;

    case FRACTUS_GRAPHIC_KIND_UNKNOWN:
    default:
        (void)snprintf(title, sizeof(title), "Dibujo Fractus-x64");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        break;
    }

    uint32_t scale = fractus_app_drawing_text_scale(framebuffer->size.height);
    fractus_font_kind font = (framebuffer->size.width <= 1024u) ? FRACTUS_FONT_SMALL : FRACTUS_FONT_ARIAL;
    int32_t pad_x = (int32_t)(((font == FRACTUS_FONT_ARIAL) ? 12u : 8u) * scale);
    int32_t pad_y = (int32_t)(((font == FRACTUS_FONT_ARIAL) ? 8u : 6u) * scale);
    int32_t title_margin = (int32_t)(((font == FRACTUS_FONT_ARIAL) ? 10u : 7u) * scale);
    int32_t line_gap = (int32_t)(((font == FRACTUS_FONT_ARIAL) ? 4u : 3u) * scale);
    int32_t margin = (int32_t)(8u * scale);
    int32_t line_step;
    int32_t bottom_reserve = margin;
    int32_t sep_inset = (int32_t)(6u * scale);

    if (fractus_font_measure_text(fonts, font, title, &title_width, &text_height) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    if (text_height <= 0) {
        text_height = (font == FRACTUS_FONT_ARIAL) ? 14 : 9;
    }
    title_width *= (int32_t)scale;
    text_height *= (int32_t)scale;
    max_text_width = title_width;
    for (i = 0u; i < line_count; ++i) {
        int32_t w = 0;
        int32_t h = 0;
        if (fractus_font_measure_text(fonts, font, lines[i], &w, &h) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        w *= (int32_t)scale;
        if (w > max_text_width) {
            max_text_width = w;
        }
    }

    line_step = text_height + line_gap;
    panel_width = max_text_width + pad_x * 2;
    if (panel_width < (int32_t)(220u * scale)) {
        panel_width = (int32_t)(220u * scale);
    }
    if (panel_width > (int32_t)framebuffer->size.width) {
        panel_width = (int32_t)framebuffer->size.width;
    }
    panel_height = pad_y + text_height + title_margin + (int32_t)line_count * line_step + pad_y;

    if (above_footer) {
        int32_t footer_text_height = 0;
        int32_t footer_height;
        if (fractus_font_measure_text(fonts, FRACTUS_FONT_ARIAL, "X", NULL, &footer_text_height) != FRACTUS_STATUS_OK ||
            footer_text_height <= 0) {
            footer_text_height = 14;
        }
        footer_height = fractus_app_drawing_footer_height(footer_text_height, scale, 2);
        bottom_reserve += footer_height;
    }

    panel_x = (int32_t)framebuffer->size.width - panel_width - margin;
    panel_y = (int32_t)framebuffer->size.height - panel_height - bottom_reserve;
    if (panel_x < 0) {
        panel_x = 0;
    }
    if (panel_y < 0) {
        panel_y = 0;
    }

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* Fondo gris oscuro (7u) con relieve biselado y texto blanco (15u) */
    (void)fractus_graphics_fill_rect(
        framebuffer,
        (fractus_rect_i32){panel_x, panel_y, panel_width, panel_height},
        7u);
    (void)fractus_graphics_rect(
        framebuffer,
        (fractus_rect_i32){panel_x, panel_y, panel_width, panel_height},
        15u);
    (void)fractus_graphics_line(framebuffer, panel_x + 1, panel_y + panel_height - 1, panel_x + panel_width - 1, panel_y + panel_height - 1, 0u);
    (void)fractus_graphics_line(framebuffer, panel_x + panel_width - 1, panel_y + 1, panel_x + panel_width - 1, panel_y + panel_height - 1, 0u);

    /* Titulo del panel */
    (void)fractus_font_draw_text_scaled(framebuffer, fonts, font, panel_x + pad_x, panel_y + pad_y, 15u, title, scale);
    {
        int32_t sep_y = panel_y + pad_y + text_height + title_margin / 2;
        (void)fractus_graphics_line(framebuffer, panel_x + sep_inset, sep_y, panel_x + panel_width - sep_inset - 1, sep_y, 8u);
        (void)fractus_graphics_line(framebuffer, panel_x + sep_inset, sep_y + 1, panel_x + panel_width - sep_inset - 1, sep_y + 1, 0u);
    }

    /* Lineas de parametros y coordenadas */
    line_y = panel_y + pad_y + text_height + title_margin;
    for (i = 0u; i < line_count; ++i) {
        (void)fractus_font_draw_text_scaled(framebuffer, fonts, font, panel_x + pad_x, line_y, 15u, lines[i], scale);
        line_y += line_step;
    }

    return FRACTUS_STATUS_OK;
}
