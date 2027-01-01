#include "app/palette_editor.h"
#include "app/files.h"
#include "app/config.h"
#include "io/formats.h"

#include <stdio.h>
#include <string.h>

static fractus_status fractus_app_set_palette_entry(
    fractus_framebuffer *framebuffer,
    uint32_t index,
    fractus_color_rgba8 color)
{
    if (framebuffer == NULL || index >= FRACTUS_PALETTE_SIZE) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_palette_set_entry(&framebuffer->palette, index, color) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    framebuffer->palette_dirty = 1;
    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_app_apply_palette_edit(
    const char *cfg_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    uint32_t index,
    fractus_color_rgba8 color)
{
    if (fractus_app_set_palette_entry(framebuffer, index, color) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_app_persist_current_palette(cfg_path, framebuffer, config);
}

static fractus_status fractus_app_apply_palette_gradient(
    const char *cfg_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    uint32_t first_index,
    uint32_t second_index)
{
    fractus_color_rgba8 first_color;
    fractus_color_rgba8 second_color;
    int32_t first_red;
    int32_t first_green;
    int32_t first_blue;
    int32_t second_red;
    int32_t second_green;
    int32_t second_blue;
    uint32_t start;
    uint32_t end;
    uint32_t span;
    uint32_t i;

    if (framebuffer == NULL || config == NULL ||
        first_index >= FRACTUS_PALETTE_SIZE ||
        second_index >= FRACTUS_PALETTE_SIZE) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (first_index == second_index) {
        return FRACTUS_STATUS_OK;
    }

    if (fractus_palette_get_entry(&framebuffer->palette, first_index, &first_color) != FRACTUS_STATUS_OK ||
        fractus_palette_get_entry(&framebuffer->palette, second_index, &second_color) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    first_red = (int32_t)first_color.r;
    first_green = (int32_t)first_color.g;
    first_blue = (int32_t)first_color.b;
    second_red = (int32_t)second_color.r;
    second_green = (int32_t)second_color.g;
    second_blue = (int32_t)second_color.b;
    start = first_index < second_index ? first_index : second_index;
    end = first_index < second_index ? second_index : first_index;
    span = end - start;

    for (i = start; i <= end; ++i) {
        uint32_t offset = i - start;
        int32_t red = (int32_t)((((uint32_t)first_red * (span - offset)) + ((uint32_t)second_red * offset)) / span);
        int32_t green = (int32_t)((((uint32_t)first_green * (span - offset)) + ((uint32_t)second_green * offset)) / span);
        int32_t blue = (int32_t)((((uint32_t)first_blue * (span - offset)) + ((uint32_t)second_blue * offset)) / span);

        if (fractus_app_set_palette_entry(framebuffer, i, fractus_app_channel_color(red, green, blue)) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return fractus_app_persist_current_palette(cfg_path, framebuffer, config);
}

static const fractus_framebuffer *fractus_app_palette_swatch_source = NULL;
static int fractus_app_palette_swatch_exclude_armed = 0;
enum {
    COLOR_WIDTH = 330, COLOR_HEIGHT = 187,
    COLOR_X = (640 - COLOR_WIDTH) / 2, COLOR_Y = (480 - COLOR_HEIGHT) / 2,
    COLOR_STEP_RIGHT = COLOR_X + 199, COLOR_FIELD_WIDTH = 48
};
static const fractus_rect_i32 color_window = {COLOR_X, COLOR_Y, COLOR_WIDTH, COLOR_HEIGHT};
static const fractus_rect_i32 color_preview = {COLOR_X + 195, COLOR_Y + 48, 120, 60};
static int fractus_app_palette_preview_armed = 0;
static fractus_rect_i32 fractus_app_palette_preview_rect;
static fractus_color_rgba8 fractus_app_palette_preview_color;

static int fractus_app_rects_overlap(fractus_rect_i32 a, fractus_rect_i32 b)
{
    return a.width > 0 && a.height > 0 && b.width > 0 && b.height > 0 &&
        a.x < b.x + b.width && b.x < a.x + a.width &&
        a.y < b.y + b.height && b.y < a.y + a.height;
}

static void paint_swatch(fractus_framebuffer *fb, fractus_rect_i32 cell, fractus_color_rgba8 color)
{
    if (!fractus_app_palette_swatch_exclude_armed || !fractus_app_rects_overlap(cell, color_window)) {
        (void)fractus_graphics_fill_rect_rgba(fb, cell, color);
        return;
    }
    /* A cell can straddle two edges of the editor. Keep both visible strips. */
    for (int y = cell.y; y < cell.y + cell.height; ++y)
        for (int x = cell.x; x < cell.x + cell.width; ++x)
            if (!fractus_ui_point_in_rect((fractus_point_i32){x, y}, color_window))
                (void)fractus_framebuffer_write_rgba(fb, x, y, color);
}

void fractus_app_arm_palette_swatches(const fractus_framebuffer *palette_framebuffer)
{
    fractus_app_palette_swatch_source = palette_framebuffer;
}

void fractus_app_arm_palette_preview(fractus_rect_i32 rect, fractus_color_rgba8 color)
{
    fractus_app_palette_preview_armed = 1;
    fractus_app_palette_preview_rect = rect;
    fractus_app_palette_preview_color = color;
}

void fractus_app_clear_palette_overlay(void)
{
    fractus_app_palette_swatch_source = NULL;
    fractus_app_palette_swatch_exclude_armed = 0;
    fractus_app_palette_preview_armed = 0;
}

void fractus_app_paint_palette_overlay(fractus_framebuffer *framebuffer)
{
    if (framebuffer != NULL && framebuffer->initialized &&
        fractus_app_palette_swatch_source != NULL &&
        fractus_app_palette_swatch_source->initialized) {
        uint32_t color_index = FRACTUS_PALETTE_OFFSET;
        int32_t row;
        int32_t column;

        for (row = 0; row < FRACTUS_APP_PALETTE_GRID_ROWS; ++row) {
            for (column = 0; column < FRACTUS_APP_PALETTE_GRID_COLUMNS; ++column) {
                fractus_rect_i32 cell = {
                    FRACTUS_APP_PALETTE_GRID_X + column * FRACTUS_APP_PALETTE_CELL_STEP_X + 1,
                    FRACTUS_APP_PALETTE_GRID_Y + row * FRACTUS_APP_PALETTE_CELL_STEP_Y + 1,
                    FRACTUS_APP_PALETTE_CELL_WIDTH - 2,
                    FRACTUS_APP_PALETTE_CELL_HEIGHT - 2};

                if (color_index < FRACTUS_PALETTE_SIZE) {
                    paint_swatch(framebuffer, cell, fractus_app_palette_swatch_source->palette.entries[color_index]);
                }
                ++color_index;
            }
        }
    }

    if (framebuffer != NULL && framebuffer->initialized && fractus_app_palette_preview_armed) {
        fractus_rect_i32 inner = fractus_app_palette_preview_rect;

        if (inner.width > 2 && inner.height > 2) {
            inner.x += 1;
            inner.y += 1;
            inner.width -= 2;
            inner.height -= 2;
            (void)fractus_graphics_fill_rect_rgba(framebuffer, inner, fractus_app_palette_preview_color);
        }
    }

    fractus_app_clear_palette_overlay();
}

static fractus_status fractus_app_draw_palette_grid(fractus_framebuffer *framebuffer)
{
    int32_t row;
    int32_t column;

    if (framebuffer == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (row = 0; row < FRACTUS_APP_PALETTE_GRID_ROWS; ++row) {
        for (column = 0; column < FRACTUS_APP_PALETTE_GRID_COLUMNS; ++column) {
            fractus_rect_i32 cell = {
                FRACTUS_APP_PALETTE_GRID_X + column * FRACTUS_APP_PALETTE_CELL_STEP_X,
                FRACTUS_APP_PALETTE_GRID_Y + row * FRACTUS_APP_PALETTE_CELL_STEP_Y,
                FRACTUS_APP_PALETTE_CELL_WIDTH,
                FRACTUS_APP_PALETTE_CELL_HEIGHT};

            if (fractus_graphics_rect(framebuffer, cell, 15u) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
        }
    }

    return FRACTUS_STATUS_OK;
}

static int fractus_app_palette_index_at(fractus_point_i32 point, uint32_t *index)
{
    int32_t relative_x = point.x - FRACTUS_APP_PALETTE_GRID_X;
    int32_t relative_y = point.y - FRACTUS_APP_PALETTE_GRID_Y;
    int32_t column;
    int32_t row;
    int32_t cell_x;
    int32_t cell_y;

    if (index == NULL || relative_x < 0 || relative_y < 0) {
        return 0;
    }

    column = relative_x / FRACTUS_APP_PALETTE_CELL_STEP_X;
    row = relative_y / FRACTUS_APP_PALETTE_CELL_STEP_Y;
    cell_x = relative_x % FRACTUS_APP_PALETTE_CELL_STEP_X;
    cell_y = relative_y % FRACTUS_APP_PALETTE_CELL_STEP_Y;

    if (column < 0 ||
        column >= FRACTUS_APP_PALETTE_GRID_COLUMNS ||
        row < 0 ||
        row >= FRACTUS_APP_PALETTE_GRID_ROWS ||
        cell_x <= 0 ||
        cell_y <= 0 ||
        cell_x >= FRACTUS_APP_PALETTE_CELL_WIDTH ||
        cell_y >= FRACTUS_APP_PALETTE_CELL_HEIGHT ||
        cell_x == FRACTUS_APP_PALETTE_CELL_WIDTH - 1 ||
        cell_y == FRACTUS_APP_PALETTE_CELL_HEIGHT - 1) {
        return 0;
    }

    *index = FRACTUS_PALETTE_OFFSET + (uint32_t)(row * FRACTUS_APP_PALETTE_GRID_COLUMNS + column);
    return 1;
}

static int fractus_app_palette_pick(
    const fractus_ui_context *ui,
    uint32_t *index,
    int *cancelled)
{
    if (cancelled != NULL) {
        *cancelled = 0;
    }

    if (ui == NULL || index == NULL) {
        return 0;
    }

    if ((ui->key_press_pending && ui->key_pressed == 27u) ||
        (ui->press_pending && ui->press_event.buttons.right)) {
        if (cancelled != NULL) {
            *cancelled = 1;
        }
        return 1;
    }

    if (ui->release_pending &&
        ui->release_event.buttons.left &&
        fractus_ui_point_in_rect(ui->release_event.position, (fractus_rect_i32)FRACTUS_APP_RECT(270, 401, 370, 420))) {
        if (cancelled != NULL) {
            *cancelled = 1;
        }
        return 1;
    }

    if (ui->release_pending &&
        ui->release_event.buttons.left &&
        fractus_app_palette_index_at(ui->release_event.position, index)) {
        return 1;
    }

    return 0;
}

static int fractus_app_palette_back_is_pressed(const fractus_ui_context *ui)
{
    return ui != NULL &&
           ui->buttons_down.left &&
           fractus_ui_point_in_rect(ui->pointer_position, (fractus_rect_i32)FRACTUS_APP_RECT(270, 401, 370, 420));
}

static int fractus_app_palette_back_was_clicked(const fractus_ui_context *ui)
{
    return ui != NULL &&
           ui->release_pending &&
           ui->release_event.buttons.left &&
           fractus_ui_point_in_rect(ui->release_event.position, (fractus_rect_i32)FRACTUS_APP_RECT(270, 401, 370, 420));
}

static const int32_t pal_x0 = 36;
static const int32_t pal_y0 = 48;

static fractus_rect_i32 color_field_layout(int channel, fractus_ui_button buttons[2])
{
    return fractus_ui_stepper_layout(COLOR_STEP_RIGHT, COLOR_Y + 48 + channel * 26, COLOR_FIELD_WIDTH, buttons);
}

static void fractus_app_init_palette_color_fields(
    fractus_ui_numeric_field *red, fractus_ui_numeric_field *green,
    fractus_ui_numeric_field *blue, fractus_color_rgba8 color)
{
    fractus_ui_numeric_field *fields[] = {red, green, blue};
    int values[] = {color.r, color.g, color.b};
    for (int i = 0; i < 3; ++i)
        if (fields[i]) fractus_ui_numeric_field_init_int(fields[i], color_field_layout(i, NULL), values[i], 0, 255);
}

static fractus_status fractus_app_render_palette_screen(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *title,
    const char *line1,
    int back_pressed)
{
    const int32_t x0 = pal_x0;
    const int32_t y0 = pal_y0;
    const fractus_app_menu_entry back_button = {
        FRACTUS_APP_RECT(x0 + 234, y0 + 353, x0 + 334, y0 + 372), 0u, 15u, "Volver"
    };

    if (framebuffer == NULL || fonts == NULL || title == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_app_render_main_menu(framebuffer, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, x0, y0, x0 + 567, y0 + 382) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, x0 + 284, y0 + 4, 15u, title) != FRACTUS_STATUS_OK ||
        fractus_app_draw_palette_grid(framebuffer) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (line1 != NULL &&
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 284, y0 + 335, 0u, line1) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_ui_draw_button(
        framebuffer,
        fonts,
        &back_button,
        back_pressed);
}

static fractus_status fractus_app_render_palette_view_current(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    int back_pressed)
{
    return fractus_app_render_palette_screen(
        framebuffer,
        fonts,
        "Paleta actual",
        "La paleta usa 256 colores RGB, con valores de 0 a 255 por canal.",
        back_pressed);
}

static fractus_status fractus_app_render_palette_color_edit(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    uint32_t palette_index,
    const fractus_ui_numeric_field *red_field,
    const fractus_ui_numeric_field *green_field,
    const fractus_ui_numeric_field *blue_field,
    const fractus_app_menu_entry *entries,
    size_t entry_count,
    int active_index)
{
    const int32_t x0 = COLOR_X;
    const int32_t y0 = COLOR_Y;
    char buffer[48];


    if (framebuffer == NULL || fonts == NULL || red_field == NULL || green_field == NULL ||
        blue_field == NULL || entries == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    snprintf(buffer, sizeof(buffer), "Índice de la paleta a modificar %u", (unsigned)palette_index);

    if (fractus_app_render_palette_screen(
            framebuffer,
            fonts,
            "Modificar un color de la paleta",
            "",
            0) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, x0, y0, x0 + COLOR_WIDTH - 1, y0 + COLOR_HEIGHT - 1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, x0 + COLOR_WIDTH / 2, y0 + 4, 15u, "Modificar color") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 32, x0 + COLOR_WIDTH - 6, y0 + 130, 8u, 0u, buffer) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + COLOR_WIDTH / 2, y0 + 138, 0u, "Ajuste los canales RGB entre 0 y 255 y pulse Guardar.") != FRACTUS_STATUS_OK ||
        fractus_graphics_rect(framebuffer, color_preview, 15u) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, color_preview.x + color_preview.width / 2, y0 + 114, 0u, "Previsualización") != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 53, 0u, "Rojo") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, red_field) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 79, 0u, "Verde") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, green_field) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 15, y0 + 105, 0u, "Azul") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, blue_field) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_ui_draw_button_list(framebuffer, fonts, entries, entry_count, active_index);
}

fractus_status fractus_app_run_palette_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_app_view *view)
{
    const int32_t x0 = pal_x0;
    const int32_t y0 = pal_y0;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_view_current(
            framebuffer,
            fonts,
            fractus_app_palette_back_is_pressed(ui)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones de botones. */
    if (ui->release_pending &&
        ui->release_event.buttons.left &&
        fractus_ui_point_in_rect(ui->release_event.position, (fractus_rect_i32)FRACTUS_APP_RECT(x0 + 234, y0 + 353, x0 + 334, y0 + 372))) {
        *view = FRACTUS_APP_VIEW_MAIN_MENU;
    }

    fractus_app_arm_palette_swatches(palette_framebuffer);
    return FRACTUS_STATUS_OK;
}

static size_t fractus_app_build_palette_color_entries(
    fractus_app_menu_entry *entries,
    size_t capacity)
{
    const int32_t x0 = COLOR_X;
    const int32_t y0 = COLOR_Y;
    enum { CHANNELS = 3 };
    fractus_app_menu_entry controls[] = {
        [2 * CHANNELS] = {FRACTUS_APP_RECT(x0 + 55, y0 + 156, x0 + 155, y0 + 176), 8u, 0u, "Guardar"},
        {FRACTUS_APP_RECT(x0 + 175, y0 + 156, x0 + 275, y0 + 176), 0u, 15u, "Cancelar"}
    };
    for (int i = 0; i < CHANNELS; ++i) {
        color_field_layout(i, &controls[2 * i]);
    }

    return fractus_app_copy_control_entries(
        entries,
        capacity,
        controls,
        FRACTUS_APP_ARRAY_COUNT(controls));
}

fractus_status fractus_app_run_palette_edit_select_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    uint32_t *palette_selected_index,
    fractus_color_rgba8 *palette_original_color,
    fractus_color_rgba8 *palette_pending_color,
    fractus_ui_numeric_field *red_field,
    fractus_ui_numeric_field *green_field,
    fractus_ui_numeric_field *blue_field,
    fractus_app_view *view)
{
    uint32_t picked_index;
    int cancelled = 0;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL ||
        palette_selected_index == NULL || palette_original_color == NULL ||
        palette_pending_color == NULL || red_field == NULL || green_field == NULL ||
        blue_field == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_screen(
            framebuffer,
            fonts,
            "Modificar un color de la paleta",
            "Seleccione el color que desea modificar.",
            fractus_app_palette_back_is_pressed(ui)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones. */
    if (fractus_app_palette_pick(ui, &picked_index, &cancelled)) {
        if (cancelled) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else {
            *palette_selected_index = picked_index;
            if (fractus_palette_get_entry(&palette_framebuffer->palette, *palette_selected_index, palette_original_color) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: reading selected palette color failed");
                *view = FRACTUS_APP_VIEW_MAIN_MENU;
            } else {
                *palette_pending_color = *palette_original_color;
                fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
                *view = FRACTUS_APP_VIEW_PALETTE_EDIT_COLOR;
            }
        }
    }

    fractus_app_arm_palette_swatches(palette_framebuffer);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_palette_edit_color_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const char *cfg_path,
    fractus_config *config,
    uint32_t palette_selected_index,
    fractus_color_rgba8 palette_original_color,
    fractus_color_rgba8 *palette_pending_color,
    fractus_ui_numeric_field *red_field,
    fractus_ui_numeric_field *green_field,
    fractus_ui_numeric_field *blue_field,
    fractus_app_view *view)
{
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    size_t dialog_entry_count;
    int32_t red;
    int32_t green;
    int32_t blue;
    int selected_menu = -1;
    int cancelled = 0;
    int skip_palette_color_menu = 0;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL || config == NULL ||
        palette_pending_color == NULL || red_field == NULL || green_field == NULL ||
        blue_field == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    dialog_entry_count = fractus_app_build_palette_color_entries(dialog_entries, FRACTUS_APP_ARRAY_COUNT(dialog_entries));
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    fractus_app_set_palette_entry(palette_framebuffer, palette_selected_index, *palette_pending_color);

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_color_edit(
            framebuffer,
            fonts,
            palette_selected_index,
            red_field,
            green_field,
            blue_field,
            dialog_entries,
            dialog_entry_count,
            fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado y raton en los campos editables con foco exclusivo. */
    red = (int32_t)palette_pending_color->r;
    green = (int32_t)palette_pending_color->g;
    blue = (int32_t)palette_pending_color->b;

    if (ui->press_pending && ui->press_event.buttons.left) {
        fractus_point_i32 click_pos = ui->press_event.position;
        if (fractus_ui_point_in_rect(click_pos, red_field->bounds)) {
            int32_t val;
            if (green_field->editing && fractus_ui_numeric_field_get_int(green_field, &val) == FRACTUS_STATUS_OK) {
                green = val;
            }
            if (blue_field->editing && fractus_ui_numeric_field_get_int(blue_field, &val) == FRACTUS_STATUS_OK) {
                blue = val;
            }
            *palette_pending_color = fractus_app_channel_color(red, green, blue);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            (void)fractus_ui_numeric_field_begin_edit(red_field);
        } else if (fractus_ui_point_in_rect(click_pos, green_field->bounds)) {
            int32_t val;
            if (red_field->editing && fractus_ui_numeric_field_get_int(red_field, &val) == FRACTUS_STATUS_OK) {
                red = val;
            }
            if (blue_field->editing && fractus_ui_numeric_field_get_int(blue_field, &val) == FRACTUS_STATUS_OK) {
                blue = val;
            }
            *palette_pending_color = fractus_app_channel_color(red, green, blue);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            (void)fractus_ui_numeric_field_begin_edit(green_field);
        } else if (fractus_ui_point_in_rect(click_pos, blue_field->bounds)) {
            int32_t val;
            if (red_field->editing && fractus_ui_numeric_field_get_int(red_field, &val) == FRACTUS_STATUS_OK) {
                red = val;
            }
            if (green_field->editing && fractus_ui_numeric_field_get_int(green_field, &val) == FRACTUS_STATUS_OK) {
                green = val;
            }
            *palette_pending_color = fractus_app_channel_color(red, green, blue);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            (void)fractus_ui_numeric_field_begin_edit(blue_field);
        } else {
            int32_t val;
            int changed = 0;
            if (red_field->editing) {
                if (fractus_ui_numeric_field_get_int(red_field, &val) == FRACTUS_STATUS_OK) {
                    red = val;
                    changed = 1;
                }
            }
            if (green_field->editing) {
                if (fractus_ui_numeric_field_get_int(green_field, &val) == FRACTUS_STATUS_OK) {
                    green = val;
                    changed = 1;
                }
            }
            if (blue_field->editing) {
                if (fractus_ui_numeric_field_get_int(blue_field, &val) == FRACTUS_STATUS_OK) {
                    blue = val;
                    changed = 1;
                }
            }
            if (changed) {
                *palette_pending_color = fractus_app_channel_color(red, green, blue);
            }
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
        }
    }

    if (red_field->editing) {
        int edit_accepted = 0;
        int edit_cancelled = 0;
        if (fractus_ui_numeric_field_handle_input(red_field, ui, fonts, &edit_accepted, &edit_cancelled) == FRACTUS_STATUS_OK) {
            if (edit_accepted) {
                int32_t val;
                if (fractus_ui_numeric_field_get_int(red_field, &val) == FRACTUS_STATUS_OK) {
                    red = val;
                    *palette_pending_color = fractus_app_channel_color(red, green, blue);
                }
                fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            } else if (edit_cancelled) {
                fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            }
        }
        skip_palette_color_menu = 1;
    } else if (green_field->editing) {
        int edit_accepted = 0;
        int edit_cancelled = 0;
        if (fractus_ui_numeric_field_handle_input(green_field, ui, fonts, &edit_accepted, &edit_cancelled) == FRACTUS_STATUS_OK) {
            if (edit_accepted) {
                int32_t val;
                if (fractus_ui_numeric_field_get_int(green_field, &val) == FRACTUS_STATUS_OK) {
                    green = val;
                    *palette_pending_color = fractus_app_channel_color(red, green, blue);
                }
                fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            } else if (edit_cancelled) {
                fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            }
        }
        skip_palette_color_menu = 1;
    } else if (blue_field->editing) {
        int edit_accepted = 0;
        int edit_cancelled = 0;
        if (fractus_ui_numeric_field_handle_input(blue_field, ui, fonts, &edit_accepted, &edit_cancelled) == FRACTUS_STATUS_OK) {
            if (edit_accepted) {
                int32_t val;
                if (fractus_ui_numeric_field_get_int(blue_field, &val) == FRACTUS_STATUS_OK) {
                    blue = val;
                    *palette_pending_color = fractus_app_channel_color(red, green, blue);
                }
                fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            } else if (edit_cancelled) {
                fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
            }
        }
        skip_palette_color_menu = 1;
    }

    /* 4. Raton y acciones de botones. */
    if (!skip_palette_color_menu &&
        fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        red = (int32_t)palette_pending_color->r;
        green = (int32_t)palette_pending_color->g;
        blue = (int32_t)palette_pending_color->b;
        if (cancelled || selected_menu == FRACTUS_APP_PALETTE_COLOR_CANCEL) {
            fractus_app_set_palette_entry(palette_framebuffer, palette_selected_index, palette_original_color);
            *view = FRACTUS_APP_VIEW_PALETTE_EDIT_SELECT;
        } else if (selected_menu == FRACTUS_APP_PALETTE_COLOR_ACCEPT) {
            if (fractus_app_apply_palette_edit(
                    cfg_path,
                    palette_framebuffer,
                    config,
                    palette_selected_index,
                    *palette_pending_color) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: saving edited palette color failed");
            }
            *view = FRACTUS_APP_VIEW_PALETTE_EDIT_SELECT;
        } else if (selected_menu == FRACTUS_APP_PALETTE_RED_DEC) {
            *palette_pending_color = fractus_app_channel_color(red - 1, green, blue);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
        } else if (selected_menu == FRACTUS_APP_PALETTE_RED_INC) {
            *palette_pending_color = fractus_app_channel_color(red + 1, green, blue);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
        } else if (selected_menu == FRACTUS_APP_PALETTE_GREEN_DEC) {
            *palette_pending_color = fractus_app_channel_color(red, green - 1, blue);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
        } else if (selected_menu == FRACTUS_APP_PALETTE_GREEN_INC) {
            *palette_pending_color = fractus_app_channel_color(red, green + 1, blue);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
        } else if (selected_menu == FRACTUS_APP_PALETTE_BLUE_DEC) {
            *palette_pending_color = fractus_app_channel_color(red, green, blue - 1);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
        } else if (selected_menu == FRACTUS_APP_PALETTE_BLUE_INC) {
            *palette_pending_color = fractus_app_channel_color(red, green, blue + 1);
            fractus_app_init_palette_color_fields(red_field, green_field, blue_field, *palette_pending_color);
        }
    }

    if (*view == FRACTUS_APP_VIEW_PALETTE_EDIT_COLOR) {
        fractus_app_set_palette_entry(palette_framebuffer, palette_selected_index, *palette_pending_color);
        fractus_app_arm_palette_preview(color_preview, *palette_pending_color);
        fractus_app_palette_swatch_exclude_armed = 1;
    }
    fractus_app_arm_palette_swatches(palette_framebuffer);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_palette_copy_source_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_color_rgba8 *palette_copy_color,
    uint32_t *palette_copy_source_index,
    fractus_app_view *view)
{
    uint32_t picked_index;
    int cancelled = 0;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL ||
        palette_copy_color == NULL || palette_copy_source_index == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_screen(
            framebuffer,
            fonts,
            "Copiar un color de la paleta",
            "Seleccione el color origen.",
            fractus_app_palette_back_is_pressed(ui)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones. */
    if (fractus_app_palette_pick(ui, &picked_index, &cancelled)) {
        if (cancelled) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (fractus_palette_get_entry(&palette_framebuffer->palette, picked_index, palette_copy_color) == FRACTUS_STATUS_OK) {
            *palette_copy_source_index = picked_index;
            *view = FRACTUS_APP_VIEW_PALETTE_COPY_TARGETS;
        } else {
            fractus_app_log("runtime: reading source palette color failed");
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        }
    }

    fractus_app_arm_palette_swatches(palette_framebuffer);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_palette_copy_targets_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const char *cfg_path,
    fractus_config *config,
    uint32_t palette_copy_source_index,
    fractus_color_rgba8 palette_copy_color,
    fractus_app_view *view)
{
    uint32_t picked_index;
    int cancelled = 0;
    char source_text[128];

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL || config == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    snprintf(source_text, sizeof(source_text), "Origen: índice %u. Seleccione destinos con el botón izquierdo. Pulse botón derecho para dejar de copiar.", (unsigned)palette_copy_source_index);

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_screen(
            framebuffer,
            fonts,
            "Copiar un color de la paleta",
            source_text,
            fractus_app_palette_back_is_pressed(ui)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones. */
    if (fractus_app_palette_pick(ui, &picked_index, &cancelled)) {
        if (cancelled) {
            if (fractus_app_persist_current_palette(cfg_path, palette_framebuffer, config) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: saving copied palette colors failed");
            }
            *view = fractus_app_palette_back_was_clicked(ui) ?
                FRACTUS_APP_VIEW_MAIN_MENU :
                FRACTUS_APP_VIEW_PALETTE_COPY_SOURCE;
        } else if (fractus_app_set_palette_entry(palette_framebuffer, picked_index, palette_copy_color) != FRACTUS_STATUS_OK) {
            fractus_app_log("runtime: applying copied palette color failed");
        }
    }

    fractus_app_arm_palette_swatches(palette_framebuffer);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_palette_gradient_first_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    uint32_t *palette_gradient_first_index,
    fractus_app_view *view)
{
    uint32_t picked_index;
    int cancelled = 0;

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL ||
        palette_gradient_first_index == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_screen(
            framebuffer,
            fonts,
            "Crear un gradiente",
            "Seleccione el primer color del gradiente.",
            fractus_app_palette_back_is_pressed(ui)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones. */
    if (fractus_app_palette_pick(ui, &picked_index, &cancelled)) {
        if (cancelled) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else {
            *palette_gradient_first_index = picked_index;
            *view = FRACTUS_APP_VIEW_PALETTE_GRADIENT_SECOND;
        }
    }

    fractus_app_arm_palette_swatches(palette_framebuffer);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_palette_gradient_second_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const char *cfg_path,
    fractus_config *config,
    uint32_t palette_gradient_first_index,
    fractus_app_view *view)
{
    uint32_t picked_index;
    int cancelled = 0;
    char first_text[160];

    if (framebuffer == NULL || palette_framebuffer == NULL || fonts == NULL || ui == NULL || config == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    snprintf(first_text, sizeof(first_text), "Primer color: índice %u. Seleccione el segundo color del gradiente. Botón derecho para cancelar.", (unsigned)palette_gradient_first_index);

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_screen(
            framebuffer,
            fonts,
            "Crear un gradiente",
            first_text,
            fractus_app_palette_back_is_pressed(ui)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones. */
    if (fractus_app_palette_pick(ui, &picked_index, &cancelled)) {
        if (cancelled) {
            *view = fractus_app_palette_back_was_clicked(ui) ?
                FRACTUS_APP_VIEW_MAIN_MENU :
                FRACTUS_APP_VIEW_PALETTE_GRADIENT_FIRST;
        } else {
            if (fractus_app_apply_palette_gradient(
                    cfg_path,
                    palette_framebuffer,
                    config,
                    palette_gradient_first_index,
                    picked_index) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: saving palette gradient failed");
            }
            *view = FRACTUS_APP_VIEW_PALETTE_GRADIENT_FIRST;
        }
    }

    fractus_app_arm_palette_swatches(palette_framebuffer);
    return FRACTUS_STATUS_OK;
}
