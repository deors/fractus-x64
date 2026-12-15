#include "ui/ui.h"

#include "platform/graphics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double fractus_ui_clamp_f64(double value, double min_value, double max_value)
{
    if (value < min_value) {
        return min_value;
    }

    if (value > max_value) {
        return max_value;
    }

    return value;
}

static int32_t fractus_ui_clamp_i32(int32_t value, int32_t min_value, int32_t max_value)
{
    if (value < min_value) {
        return min_value;
    }

    if (value > max_value) {
        return max_value;
    }

    return value;
}

static int fractus_ui_numeric_char_allowed(
    const fractus_ui_numeric_field *field,
    char value,
    size_t position)
{
    size_t i;

    if (value >= '0' && value <= '9') {
        return 1;
    }

    if ((value == '-' || value == '+') && position == 0u) {
        return field->text[0] != '-' && field->text[0] != '+';
    }

    if ((value == '.' || value == ',') && field->kind == FRACTUS_UI_NUMERIC_FLOAT) {
        for (i = 0u; field->text[i] != '\0'; ++i) {
            if (field->text[i] == '.' || field->text[i] == ',') {
                return 0;
            }
        }
        return 1;
    }

    return 0;
}

static int fractus_ui_numeric_text_fits(
    const fractus_ui_numeric_field *field,
    const fractus_font_library *fonts,
    const char *text)
{
    int32_t width;
    int32_t available_width;

    if (field == NULL || text == NULL) {
        return 0;
    }

    if (fonts == NULL || !fonts->initialized) {
        return strlen(text) < sizeof(field->text) - 1u;
    }

    if (fractus_font_measure_text(fonts, FRACTUS_FONT_SMALL, text, &width, NULL) != FRACTUS_STATUS_OK) {
        return 0;
    }

    available_width = field->bounds.width - 12;
    if (available_width < 1) {
        available_width = 1;
    }

    return width <= available_width;
}

static fractus_status fractus_ui_numeric_field_insert_char(
    fractus_ui_numeric_field *field,
    const fractus_font_library *fonts,
    char value)
{
    size_t length;
    size_t i;
    char candidate[32];

    if (field == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (value == ',') {
        value = '.';
    }

    length = strlen(field->text);
    if (length + 1u >= sizeof(field->text)) {
        return FRACTUS_STATUS_OK;
    }

    if (!fractus_ui_numeric_char_allowed(field, value, field->cursor)) {
        return FRACTUS_STATUS_OK;
    }

    memcpy(candidate, field->text, field->cursor);
    candidate[field->cursor] = value;
    memcpy(candidate + field->cursor + 1u, field->text + field->cursor, length - field->cursor + 1u);
    if (!fractus_ui_numeric_text_fits(field, fonts, candidate)) {
        return FRACTUS_STATUS_OK;
    }

    for (i = length + 1u; i > field->cursor; --i) {
        field->text[i] = field->text[i - 1u];
    }

    field->text[field->cursor] = value;
    ++field->cursor;
    return FRACTUS_STATUS_OK;
}

static void fractus_ui_numeric_field_delete_left(fractus_ui_numeric_field *field)
{
    size_t length;
    size_t i;

    if (field == NULL || field->cursor == 0u) {
        return;
    }

    length = strlen(field->text);
    for (i = field->cursor - 1u; i < length; ++i) {
        field->text[i] = field->text[i + 1u];
    }

    --field->cursor;
}

static void fractus_ui_numeric_field_delete_at(fractus_ui_numeric_field *field)
{
    size_t length;
    size_t i;

    if (field == NULL) {
        return;
    }

    length = strlen(field->text);
    if (field->cursor >= length) {
        return;
    }

    for (i = field->cursor; i < length; ++i) {
        field->text[i] = field->text[i + 1u];
    }
}

fractus_status fractus_ui_numeric_field_init_int(
    fractus_ui_numeric_field *field,
    fractus_rect_i32 bounds,
    int32_t value,
    int32_t min_value,
    int32_t max_value)
{
    int32_t clamped;

    if (field == NULL || bounds.width <= 0 || bounds.height <= 0 || min_value > max_value) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    clamped = fractus_ui_clamp_i32(value, min_value, max_value);
    memset(field, 0, sizeof(*field));
    field->bounds = bounds;
    field->kind = FRACTUS_UI_NUMERIC_INT;
    field->min_value = (double)min_value;
    field->max_value = (double)max_value;
    field->precision = 0;
    snprintf(field->text, sizeof(field->text), "%d", (int)clamped);
    snprintf(field->original_text, sizeof(field->original_text), "%s", field->text);
    field->cursor = strlen(field->text);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_ui_numeric_field_init_float(
    fractus_ui_numeric_field *field,
    fractus_rect_i32 bounds,
    double value,
    double min_value,
    double max_value,
    int precision)
{
    double clamped;

    if (field == NULL || bounds.width <= 0 || bounds.height <= 0 || min_value > max_value || precision < 0 || precision > 9) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    clamped = fractus_ui_clamp_f64(value, min_value, max_value);
    memset(field, 0, sizeof(*field));
    field->bounds = bounds;
    field->kind = FRACTUS_UI_NUMERIC_FLOAT;
    field->min_value = min_value;
    field->max_value = max_value;
    field->precision = precision;
    snprintf(field->text, sizeof(field->text), "%.*f", precision, clamped);
    snprintf(field->original_text, sizeof(field->original_text), "%s", field->text);
    field->cursor = strlen(field->text);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_ui_numeric_field_begin_edit(fractus_ui_numeric_field *field)
{
    if (field == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    snprintf(field->original_text, sizeof(field->original_text), "%s", field->text);
    field->cursor = strlen(field->text);
    field->editing = 1;
    return FRACTUS_STATUS_OK;
}

void fractus_ui_numeric_field_cancel_edit(fractus_ui_numeric_field *field)
{
    if (field == NULL) {
        return;
    }

    snprintf(field->text, sizeof(field->text), "%s", field->original_text);
    field->cursor = strlen(field->text);
    field->editing = 0;
}

fractus_status fractus_ui_numeric_field_get_int(
    const fractus_ui_numeric_field *field,
    int32_t *value)
{
    char *end;
    long parsed;

    if (field == NULL || value == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    parsed = strtol(field->text, &end, 10);
    if (end == field->text || *end != '\0') {
        return FRACTUS_STATUS_ERROR;
    }

    *value = fractus_ui_clamp_i32((int32_t)parsed, (int32_t)field->min_value, (int32_t)field->max_value);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_ui_numeric_field_get_float(
    const fractus_ui_numeric_field *field,
    double *value)
{
    char *end;
    double parsed;

    if (field == NULL || value == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    parsed = strtod(field->text, &end);
    if (end == field->text || *end != '\0') {
        return FRACTUS_STATUS_ERROR;
    }

    *value = fractus_ui_clamp_f64(parsed, field->min_value, field->max_value);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_ui_numeric_field_handle_input(
    fractus_ui_numeric_field *field,
    const fractus_ui_context *ui,
    const fractus_font_library *fonts,
    int *accepted,
    int *cancelled)
{
    size_t i;

    if (field == NULL || ui == NULL || !ui->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (accepted != NULL) {
        *accepted = 0;
    }
    if (cancelled != NULL) {
        *cancelled = 0;
    }

    if (!field->editing) {
        if (ui->release_pending &&
            ui->release_event.buttons.left &&
            fractus_ui_point_in_rect(ui->release_event.position, field->bounds)) {
            return fractus_ui_numeric_field_begin_edit(field);
        }
        return FRACTUS_STATUS_OK;
    }

    if (ui->key_press_pending) {
        switch (ui->key_pressed) {
        case FRACTUS_PLATFORM_KEY_ESCAPE:
            fractus_ui_numeric_field_cancel_edit(field);
            if (cancelled != NULL) {
                *cancelled = 1;
            }
            return FRACTUS_STATUS_OK;
        case FRACTUS_PLATFORM_KEY_RETURN:
            field->editing = 0;
            if (accepted != NULL) {
                *accepted = 1;
            }
            return FRACTUS_STATUS_OK;
        case FRACTUS_PLATFORM_KEY_BACKSPACE:
            fractus_ui_numeric_field_delete_left(field);
            return FRACTUS_STATUS_OK;
        case FRACTUS_PLATFORM_KEY_DELETE:
            fractus_ui_numeric_field_delete_at(field);
            return FRACTUS_STATUS_OK;
        case FRACTUS_PLATFORM_KEY_LEFT:
            if (field->cursor > 0u) {
                --field->cursor;
            }
            return FRACTUS_STATUS_OK;
        case FRACTUS_PLATFORM_KEY_RIGHT:
            if (field->cursor < strlen(field->text)) {
                ++field->cursor;
            }
            return FRACTUS_STATUS_OK;
        case FRACTUS_PLATFORM_KEY_HOME:
            field->cursor = 0u;
            return FRACTUS_STATUS_OK;
        case FRACTUS_PLATFORM_KEY_END:
            field->cursor = strlen(field->text);
            return FRACTUS_STATUS_OK;
        default:
            break;
        }
    }

    if (ui->text_input_pending) {
        for (i = 0u; ui->text_input[i] != '\0'; ++i) {
            if (fractus_ui_numeric_field_insert_char(field, fonts, ui->text_input[i]) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
        }
    }

    return FRACTUS_STATUS_OK;
}
