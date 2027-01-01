#include "ui/ui.h"

#include "platform/graphics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

fractus_status fractus_ui_draw_text_centered(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_font_kind kind,
    int32_t center_x,
    int32_t y,
    uint8_t color_index,
    const char *text)
{
    int32_t width;

    if (fonts == NULL || !fonts->initialized) {
        return FRACTUS_STATUS_OK;
    }

    if (fractus_font_measure_text(fonts, kind, text, &width, NULL) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_font_draw_text(framebuffer, fonts, kind, center_x - width / 2, y, color_index, text);
}

fractus_status fractus_ui_draw_text_left(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_font_kind kind,
    int32_t x,
    int32_t y,
    uint8_t color_index,
    const char *text)
{
    if (fonts == NULL || !fonts->initialized) {
        return FRACTUS_STATUS_OK;
    }

    return fractus_font_draw_text(framebuffer, fonts, kind, x, y, color_index, text);
}

fractus_status fractus_ui_fill_edges(
    fractus_framebuffer *framebuffer,
    int32_t x1,
    int32_t y1,
    int32_t x2,
    int32_t y2,
    uint8_t border_color,
    uint8_t fill_color)
{
    return fractus_graphics_fill_rect(
        framebuffer,
        (fractus_rect_i32){x1, y1, x2 - x1 + 1, y2 - y1 + 1},
        fill_color) == FRACTUS_STATUS_OK &&
        fractus_graphics_rect(
            framebuffer,
            (fractus_rect_i32){x1, y1, x2 - x1 + 1, y2 - y1 + 1},
            border_color) == FRACTUS_STATUS_OK
        ? FRACTUS_STATUS_OK
        : FRACTUS_STATUS_ERROR;
}

fractus_status fractus_ui_draw_window(
    fractus_framebuffer *framebuffer,
    int32_t x1,
    int32_t y1,
    int32_t x2,
    int32_t y2)
{
    if (fractus_ui_fill_edges(framebuffer, x1, y1, x2 - 1, y2 - 1, 7u, 8u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1, y2, x2, y2, 0u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x2, y2, x2, y1, 0u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 1, y2 - 2, x1 + 1, y1 + 1, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 1, y1 + 1, x2 - 2, y1 + 1, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 4, y1 + 22, x1 + 4, y1 + 4, 7u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 4, y1 + 4, x2 - 5, y1 + 4, 7u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 4, y1 + 23, x2 - 4, y1 + 23, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x2 - 4, y1 + 23, x2 - 4, y1 + 4, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(framebuffer, (fractus_rect_i32){x1 + 5, y1 + 5, x2 - x1 - 9, 18}, 5u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_ui_draw_frame(
    fractus_framebuffer *framebuffer,
    int32_t x1,
    int32_t y1,
    int32_t x2,
    int32_t y2)
{
    if (fractus_ui_fill_edges(framebuffer, x1, y1, x2 - 1, y2 - 1, 7u, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 1, y2 - 2, x1 + 1, y1 + 1, 0u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 1, y1 + 1, x2 - 2, y1 + 1, 0u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1, y2, x2, y2, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x2, y2, x2, y1, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 1, y2 - 1, x2 - 1, y2 - 1, 8u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x2 - 1, y2 - 1, x2 - 1, y1 + 1, 8u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_ui_draw_group_box(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    int32_t x1,
    int32_t y1,
    int32_t x2,
    int32_t y2,
    uint8_t frame_color,
    uint8_t text_color,
    const char *title)
{
    int32_t title_width;

    if (fractus_graphics_rect(framebuffer, (fractus_rect_i32){x1, y1, x2 - x1, y2 - y1}, 7u) != FRACTUS_STATUS_OK ||
        fractus_graphics_rect(framebuffer, (fractus_rect_i32){x1 + 1, y1 + 1, x2 - x1, y2 - y1}, 15u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fonts == NULL || !fonts->initialized) {
        return FRACTUS_STATUS_OK;
    }

    if (fractus_font_measure_text(fonts, FRACTUS_FONT_SMALL, title, &title_width, NULL) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_graphics_line(framebuffer, x1 + 4, y1, x1 + 6 + title_width, y1, frame_color) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, x1 + 4, y1 + 1, x1 + 6 + title_width, y1 + 1, frame_color) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x1 + 6, y1 - 4, text_color, title);
}

fractus_status fractus_ui_draw_button(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_ui_button *entry,
    int pressed)
{
    int32_t x1;
    int32_t y1;
    int32_t x2;
    int32_t y2;
    int32_t text_y;
    int disabled;
    uint8_t dark_edge;

    if (framebuffer == NULL || fonts == NULL || entry == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    x1 = entry->bounds.x;
    y1 = entry->bounds.y;
    x2 = entry->bounds.x + entry->bounds.width - 1;
    y2 = entry->bounds.y + entry->bounds.height - 1;
    disabled = entry->text_color == 7u;
    dark_edge = disabled ? 7u : 0u;
    if (!pressed) {
        if (fractus_graphics_line(framebuffer, x1 + 1, y1, x2 - 1, y1, dark_edge) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x2, y1 + 1, x2, y2 - 1, dark_edge) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x2 - 1, y2, x1 + 1, y2, dark_edge) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1, y2 - 1, x1, y1 + 1, dark_edge) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1 + 1, y2 - 2, x1 + 1, y1 + 1, 15u) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1 + 1, y1 + 1, x2 - 2, y1 + 1, 15u) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1 + 2, y2 - 3, x1 + 2, y1 + 2, 15u) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1 + 2, y1 + 2, x2 - 3, y1 + 2, 15u) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1 + 1, y2 - 1, x2 - 1, y2 - 1, 7u) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x2 - 1, y2 - 1, x2 - 1, y1 + 1, 7u) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1 + 2, y2 - 2, x2 - 2, y2 - 2, 7u) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x2 - 2, y2 - 2, x2 - 2, y1 + 2, 7u) != FRACTUS_STATUS_OK ||
            fractus_graphics_fill_rect(framebuffer, (fractus_rect_i32){x1 + 3, y1 + 3, x2 - x1 - 5, y2 - y1 - 5}, entry->fill_color) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        text_y = (y1 + y2) / 2 - 5;
    } else {
        if (fractus_graphics_line(framebuffer, x1 + 1, y1, x2 - 1, y1, dark_edge) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x2, y1 + 1, x2, y2 - 1, dark_edge) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x2 - 1, y2, x1 + 1, y2, dark_edge) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1, y2 - 1, x1, y1 + 1, dark_edge) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1 + 1, y2 - 1, x1 + 1, y1 + 1, 7u) != FRACTUS_STATUS_OK ||
            fractus_graphics_line(framebuffer, x1 + 1, y1 + 1, x2 - 1, y1 + 1, 7u) != FRACTUS_STATUS_OK ||
            fractus_graphics_fill_rect(framebuffer, (fractus_rect_i32){x1 + 2, y1 + 2, x2 - x1 - 2, y2 - y1 - 2}, entry->fill_color) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        text_y = (y1 + y2) / 2 - 4;
    }

    return fractus_ui_draw_text_centered(
        framebuffer,
        fonts,
        FRACTUS_FONT_SMALL,
        (x1 + x2) / 2,
        text_y,
        entry->text_color,
        entry->label);
}

fractus_status fractus_ui_draw_button_list(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_ui_button *entries,
    size_t entry_count,
    int active_index)
{
    size_t i;

    if (framebuffer == NULL || fonts == NULL || entries == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0u; i < entry_count; ++i) {
        if (fractus_ui_draw_button(framebuffer, fonts, &entries[i], active_index == (int)i && entries[i].text_color != 7u) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_ui_draw_radio_mark(
    fractus_framebuffer *framebuffer,
    int32_t center_x,
    int32_t center_y,
    int selected, uint8_t border)
{
    if (fractus_graphics_line(framebuffer, center_x - 2, center_y - 4, center_x + 2, center_y - 4, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x - 4, center_y - 3, center_x + 4, center_y - 3, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(framebuffer, (fractus_rect_i32){center_x - 4, center_y - 2, 9, 5}, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x - 4, center_y + 3, center_x + 4, center_y + 3, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x - 2, center_y + 4, center_x + 2, center_y + 4, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x - 2, center_y - 5, center_x + 2, center_y - 5, border) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x - 4, center_y - 4, center_x - 3, center_y - 4, border) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x + 3, center_y - 4, center_x + 4, center_y - 4, border) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x - 5, center_y - 3, center_x - 5, center_y + 3, border) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x + 5, center_y - 3, center_x + 5, center_y + 3, border) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x - 4, center_y + 4, center_x - 3, center_y + 4, border) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x + 3, center_y + 4, center_x + 4, center_y + 4, border) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, center_x - 2, center_y + 5, center_x + 2, center_y + 5, border) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (selected &&
        (fractus_graphics_line(framebuffer, center_x - 1, center_y - 2, center_x + 1, center_y - 2, 0u) != FRACTUS_STATUS_OK ||
         fractus_graphics_line(framebuffer, center_x - 2, center_y - 1, center_x + 2, center_y - 1, 0u) != FRACTUS_STATUS_OK ||
         fractus_graphics_fill_rect(framebuffer, (fractus_rect_i32){center_x - 2, center_y, 5, 2}, 0u) != FRACTUS_STATUS_OK ||
         fractus_graphics_line(framebuffer, center_x - 1, center_y + 2, center_x + 1, center_y + 2, 0u) != FRACTUS_STATUS_OK)) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_ui_draw_radio_option(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_ui_radio_option *option,
    int selected,
    int active)
{
    int32_t center_y;
    uint8_t text_color;

    if (framebuffer == NULL || fonts == NULL || option == NULL || option->label == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    center_y = option->bounds.y + option->bounds.height / 2;
    text_color = active ? 6u : 0u;

    if (fractus_ui_draw_radio_mark(framebuffer, option->bounds.x + 8, center_y, selected, 0u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_ui_draw_text_left(
        framebuffer,
        fonts,
        FRACTUS_FONT_SMALL,
        option->bounds.x + 18,
        center_y - 5,
        text_color,
        option->label);
}

fractus_status fractus_ui_draw_disabled_radio(fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts, const fractus_ui_radio_option *option)
{
    if (!framebuffer || !fonts || !option || !option->label) return FRACTUS_STATUS_INVALID_ARGUMENT;
    int32_t y = option->bounds.y + option->bounds.height / 2;
    if (fractus_ui_draw_radio_mark(framebuffer, option->bounds.x + 8, y, 0, 7u) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    return fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL,
        option->bounds.x + 18, y - 5, 7u, option->label);
}

fractus_status fractus_ui_draw_radio_list(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_ui_radio_option *options,
    size_t option_count,
    int selected_index,
    int active_index)
{
    size_t i;

    if (framebuffer == NULL || fonts == NULL || options == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0u; i < option_count; ++i) {
        if (fractus_ui_draw_radio_option(
                framebuffer,
                fonts,
                &options[i],
                selected_index == (int)i,
                active_index == (int)i) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_ui_draw_value_box(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    int32_t x1,
    int32_t y1,
    int32_t x2,
    int32_t y2,
    const char *value)
{
    if (framebuffer == NULL || fonts == NULL || value == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_ui_draw_frame(framebuffer, x1, y1, x2, y2) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_ui_draw_text_centered(
        framebuffer,
        fonts,
        FRACTUS_FONT_SMALL,
        (x1 + x2) / 2,
        y1 + 5,
        0u,
        value);
}

fractus_status fractus_ui_draw_numeric_field(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_ui_numeric_field *field)
{
    char prefix[32];
    int32_t prefix_width = 0;
    int32_t text_x;
    int32_t text_y;
    size_t prefix_length;

    if (framebuffer == NULL || fonts == NULL || field == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (!field->editing) {
        return fractus_ui_draw_value_box(
            framebuffer,
            fonts,
            field->bounds.x,
            field->bounds.y,
            field->bounds.x + field->bounds.width - 1,
            field->bounds.y + field->bounds.height - 1,
            field->text);
    }

    if (fractus_ui_draw_frame(
            framebuffer,
            field->bounds.x,
            field->bounds.y,
            field->bounds.x + field->bounds.width - 1,
            field->bounds.y + field->bounds.height - 1) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    text_x = field->bounds.x + 6;
    text_y = field->bounds.y + 5;
    if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, text_x, text_y, 0u, field->text) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fonts->initialized) {
        prefix_length = field->cursor;
        if (prefix_length >= sizeof(prefix)) {
            prefix_length = sizeof(prefix) - 1u;
        }
        memcpy(prefix, field->text, prefix_length);
        prefix[prefix_length] = '\0';

        if (fractus_font_measure_text(fonts, FRACTUS_FONT_SMALL, prefix, &prefix_width, NULL) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return fractus_graphics_line(
        framebuffer,
        text_x + prefix_width,
        field->bounds.y + 4,
        text_x + prefix_width,
        field->bounds.y + field->bounds.height - 5,
        0u);
}
