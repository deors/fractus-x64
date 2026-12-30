#include "ui/ui.h"

#include <math.h>

fractus_rect_i32 fractus_ui_stepper_layout(int32_t right, int32_t y, int32_t field_width,
    fractus_ui_button buttons[2])
{
    const int width = FRACTUS_UI_STEP_BUTTON_WIDTH;
    const int height = FRACTUS_UI_STEP_HEIGHT;
    const int gap = FRACTUS_UI_STEP_GAP;
    int32_t plus = right - FRACTUS_UI_STEP_INSET - width + 1;
    int32_t minus = plus - gap - width;
    if (buttons) {
        buttons[0] = (fractus_ui_button){{minus, y, width, height}, 8u, 0u, "-"};
        buttons[1] = (fractus_ui_button){{plus, y, width, height}, 8u, 0u, "+"};
    }
    return (fractus_rect_i32){minus - gap - field_width, y, field_width, height};
}

fractus_status fractus_ui_stepper_init(fractus_ui_stepper *row, fractus_ui_numeric_field *field,
    const char *label, int32_t left, int32_t right, int32_t y, int32_t field_width, double step)
{
    const int width = FRACTUS_UI_STEP_BUTTON_WIDTH;
    const int height = FRACTUS_UI_STEP_HEIGHT;
    const int gap = FRACTUS_UI_STEP_GAP;
    const int inset = FRACTUS_UI_STEP_INSET;
    int64_t available = (int64_t)right - left + 1 - 2*inset - 2*(width + gap);
    if (!row || !field || !label || left < 0 || right <= left || y < 0 || y > INT32_MAX - height ||
        field_width <= 0 || field_width > available ||
        !isfinite(step) || step <= 0) return FRACTUS_STATUS_INVALID_ARGUMENT;

    *row = (fractus_ui_stepper){
        .field = field, .label = label, .label_position = {left + inset, y + 5}, .step = step
    };
    field->bounds = fractus_ui_stepper_layout(right, y, field_width, row->buttons);
    return FRACTUS_STATUS_OK;
}

void fractus_ui_stepper_options(const fractus_ui_stepper *row, fractus_ui_menu_option options[2])
{
    options[0].bounds = row->buttons[0].bounds;
    options[1].bounds = row->buttons[1].bounds;
}

fractus_status fractus_ui_draw_stepper(fractus_framebuffer *fb, const fractus_font_library *fonts,
    const fractus_ui_stepper *row, int active)
{
    if (!fb || !fonts || !row || !row->field || !row->label) return FRACTUS_STATUS_INVALID_ARGUMENT;
    int32_t label_width;
    if (fractus_font_measure_text(fonts, FRACTUS_FONT_SMALL, row->label, &label_width, NULL) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    if (label_width > row->field->bounds.x - row->label_position.x)
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, row->label_position.x,
            row->label_position.y, 0u, row->label) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(fb, fonts, row->field) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    return fractus_ui_draw_button_list(fb, fonts, row->buttons, 2, active);
}

fractus_status fractus_ui_stepper_apply(fractus_ui_stepper *row, int button)
{
    if (!row || !row->field || (button != FRACTUS_UI_STEP_MINUS && button != FRACTUS_UI_STEP_PLUS))
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    fractus_ui_numeric_field *field = row->field;
    double delta = button == FRACTUS_UI_STEP_PLUS ? row->step : -row->step;
    if (field->kind == FRACTUS_UI_NUMERIC_INT) {
        int32_t value;
        if (trunc(delta) != delta) return FRACTUS_STATUS_INVALID_ARGUMENT;
        if (fractus_ui_numeric_field_get_int(field, &value) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
        double next = fmax(field->min_value, fmin(field->max_value, value + delta));
        return fractus_ui_numeric_field_init_int(field, field->bounds, (int32_t)next,
            (int32_t)field->min_value, (int32_t)field->max_value);
    }
    if (field->kind == FRACTUS_UI_NUMERIC_FLOAT) {
        double value;
        if (fractus_ui_numeric_field_get_float(field, &value) != FRACTUS_STATUS_OK || !isfinite(value))
            return FRACTUS_STATUS_ERROR;
        double next = value + delta;
        /* Avoid displaying a negative zero after repeated decimal steps. */
        if (fabs(next) < 0.5 * pow(10.0, -field->precision)) next = 0;
        return fractus_ui_numeric_field_init_float(field, field->bounds, next,
            field->min_value, field->max_value, field->precision);
    }
    return FRACTUS_STATUS_INVALID_ARGUMENT;
}
