#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "app/fractal.h"

#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

fractus_rect_i32 fractus_app_parameter_radio_bounds(int32_t right, int32_t y, int column)
{
    fractus_rect_i32 bounds = fractus_ui_stepper_layout(right, y, 73, NULL);
    if (column == 1) {
        bounds.x += bounds.width;
        bounds.width = right - FRACTUS_UI_STEP_INSET + 1 - bounds.x;
    }
    return bounds;
}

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
        (void)fractus_ui_numeric_field_init_int(red_field, fractus_ui_stepper_layout(x0 + 219, y0 + 48, 58, NULL), (int32_t)color.r, 0, 255);
    }
    if (green_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(green_field, fractus_ui_stepper_layout(x0 + 219, y0 + 74, 58, NULL), (int32_t)color.g, 0, 255);
    }
    if (blue_field != NULL) {
        (void)fractus_ui_numeric_field_init_int(blue_field, fractus_ui_stepper_layout(x0 + 219, y0 + 100, 58, NULL), (int32_t)color.b, 0, 255);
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
           fractus_app_view_uses_projection(view);
}

int fractus_app_view_uses_projection(fractus_app_view view)
{
    return view == FRACTUS_APP_VIEW_FERN || view == FRACTUS_APP_VIEW_HONDA || view == FRACTUS_APP_VIEW_MOUNTAINS ||
        view == FRACTUS_APP_VIEW_CURVE || view == FRACTUS_APP_VIEW_ATTRACTOR_2D || view == FRACTUS_APP_VIEW_ATTRACTOR_3D;
}

int fractus_app_view_supports_zone_selection(fractus_app_view view)
{
    return view == FRACTUS_APP_VIEW_MANDELBROT ||
           view == FRACTUS_APP_VIEW_MANDELBROT_DEM ||
           view == FRACTUS_APP_VIEW_JULIA ||
           view == FRACTUS_APP_VIEW_JULIA_DEM ||
           view == FRACTUS_APP_VIEW_BIOMORPH ||
           fractus_app_view_uses_projection(view);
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
