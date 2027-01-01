#include "app/attractor_view.h"
#include <stdio.h>
#include <stdlib.h>

const fractus_ui_radio_option fractus_projection_options[4] = {
    {FRACTUS_APP_RECT(438, 277, 478, 297), "X-Z"},
    {FRACTUS_APP_RECT(481, 277, 521, 297), "X-Y"},
    {FRACTUS_APP_RECT(524, 277, 564, 297), "Y-Z"},
    {FRACTUS_APP_RECT(568, 277, 608, 297), "3D"}
};

static void fractus_app_draw_line(
    fractus_framebuffer *framebuffer,
    int32_t x0,
    int32_t y0,
    int32_t x1,
    int32_t y1,
    uint8_t color,
    fractus_rect_i32 clip)
{
    int32_t dx = abs(x1 - x0);
    int32_t dy = -abs(y1 - y0);
    int32_t sx = (x0 < x1) ? 1 : -1;
    int32_t sy = (y0 < y1) ? 1 : -1;
    int32_t err = dx + dy;
    int32_t clip_x2 = clip.x + clip.width;
    int32_t clip_y2 = clip.y + clip.height;
    int32_t pitch = (int32_t)framebuffer->pitch_pixels;

    while (1) {
        if (x0 >= clip.x && x0 < clip_x2 && y0 >= clip.y && y0 < clip_y2) {
            framebuffer->index_pixels[(size_t)y0 * (size_t)pitch + (size_t)x0] = color;
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        {
            int32_t e2 = 2 * err;
            if (e2 >= dy) {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y0 += sy;
            }
        }
    }
}

static void draw_axes(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_rect_i32 box,
    double rot_x,
    double rot_y,
    double rot_z)
{
    int32_t cx = box.x + box.width / 2;
    int32_t cy = box.y + box.height / 2;
    const double L_axis = 22.0;
    const double L_label = 30.0;
    double ux, vx, uy, vy, uz, vz;
    double lx, ly;
    int32_t px_x, py_x, px_y, py_y, px_z, py_z;
    int32_t lbl_x, lbl_y;

    /* 1. Fondo y marco 3D */
    (void)fractus_ui_fill_edges(framebuffer, box.x, box.y, box.x + box.width, box.y + box.height, 0u, 0u);
    (void)fractus_ui_draw_frame(framebuffer, box.x, box.y, box.x + box.width, box.y + box.height);

    /* 2. Proyección 3D de las lineas de los ejes */
    fractus_flow_project_point_3d(L_axis, 0.0, 0.0, rot_x, rot_y, rot_z, &ux, &vx);
    fractus_flow_project_point_3d(0.0, L_axis, 0.0, rot_x, rot_y, rot_z, &uy, &vy);
    fractus_flow_project_point_3d(0.0, 0.0, L_axis, rot_x, rot_y, rot_z, &uz, &vz);

    px_x = cx + (int32_t)(ux + (ux >= 0.0 ? 0.5 : -0.5));
    py_x = cy - (int32_t)(vx + (vx >= 0.0 ? 0.5 : -0.5));
    px_y = cx + (int32_t)(uy + (uy >= 0.0 ? 0.5 : -0.5));
    py_y = cy - (int32_t)(vy + (vy >= 0.0 ? 0.5 : -0.5));
    px_z = cx + (int32_t)(uz + (uz >= 0.0 ? 0.5 : -0.5));
    py_z = cy - (int32_t)(vz + (vz >= 0.0 ? 0.5 : -0.5));

    /* 3. Semiejes negativos atenuados */
    fractus_app_draw_line(framebuffer, cx, cy, cx - (int32_t)(ux * 0.6), cy + (int32_t)(vx * 0.6), 8u, box);
    fractus_app_draw_line(framebuffer, cx, cy, cx - (int32_t)(uy * 0.6), cy + (int32_t)(vy * 0.6), 8u, box);
    fractus_app_draw_line(framebuffer, cx, cy, cx - (int32_t)(uz * 0.6), cy + (int32_t)(vz * 0.6), 8u, box);

    /* 4. Semiejes positivos con colores distintivos */
    fractus_app_draw_line(framebuffer, cx, cy, px_x, py_x, 12u, box); /* X: Rojo */
    fractus_app_draw_line(framebuffer, cx, cy, px_y, py_y, 10u, box); /* Y: Verde */
    fractus_app_draw_line(framebuffer, cx, cy, px_z, py_z, 11u, box); /* Z: Cyan */

    /* 5. Punto de origen */
    if (cx >= box.x && cx < box.x + box.width && cy >= box.y && cy < box.y + box.height) {
        framebuffer->index_pixels[(size_t)cy * framebuffer->pitch_pixels + (size_t)cx] = 15u;
    }

    /* 6. Etiquetas separadas de los extremos de los ejes */
    /* Eje X */
    fractus_flow_project_point_3d(L_label, 0.0, 0.0, rot_x, rot_y, rot_z, &lx, &ly);
    lbl_x = cx + (int32_t)(lx + (lx >= 0.0 ? 0.5 : -0.5)) - 2;
    lbl_y = cy - (int32_t)(ly + (ly >= 0.0 ? 0.5 : -0.5)) - 4;
    if (lbl_x < box.x + 3) lbl_x = box.x + 3;
    if (lbl_x > box.x + box.width - 9) lbl_x = box.x + box.width - 9;
    if (lbl_y < box.y + 3) lbl_y = box.y + 3;
    if (lbl_y > box.y + box.height - 12) lbl_y = box.y + box.height - 12;
    (void)fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, lbl_x, lbl_y, 12u, "X");

    /* Eje Y */
    fractus_flow_project_point_3d(0.0, L_label, 0.0, rot_x, rot_y, rot_z, &lx, &ly);
    lbl_x = cx + (int32_t)(lx + (lx >= 0.0 ? 0.5 : -0.5)) - 2;
    lbl_y = cy - (int32_t)(ly + (ly >= 0.0 ? 0.5 : -0.5)) - 4;
    if (lbl_x < box.x + 3) lbl_x = box.x + 3;
    if (lbl_x > box.x + box.width - 9) lbl_x = box.x + box.width - 9;
    if (lbl_y < box.y + 3) lbl_y = box.y + 3;
    if (lbl_y > box.y + box.height - 12) lbl_y = box.y + box.height - 12;
    (void)fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, lbl_x, lbl_y, 10u, "Y");

    /* Eje Z */
    fractus_flow_project_point_3d(0.0, 0.0, L_label, rot_x, rot_y, rot_z, &lx, &ly);
    lbl_x = cx + (int32_t)(lx + (lx >= 0.0 ? 0.5 : -0.5)) - 2;
    lbl_y = cy - (int32_t)(ly + (ly >= 0.0 ? 0.5 : -0.5)) - 4;
    if (lbl_x < box.x + 3) lbl_x = box.x + 3;
    if (lbl_x > box.x + box.width - 9) lbl_x = box.x + box.width - 9;
    if (lbl_y < box.y + 3) lbl_y = box.y + 3;
    if (lbl_y > box.y + box.height - 12) lbl_y = box.y + box.height - 12;
    (void)fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, lbl_x, lbl_y, 11u, "Z");
}

enum { LEFT = 428, RIGHT = 618 };

fractus_rect_i32 fractus_projection_box(int offset_x)
{
    return (fractus_rect_i32){LEFT + offset_x + 10, FRACTUS_PROJECTION_TOP + 44, 73, 92};
}

fractus_rect_i32 fractus_angle_bounds(int axis, int offset_x)
{
    return (fractus_rect_i32){RIGHT + offset_x - 57, fractus_projection_box(offset_x).y + 10 + 26 * axis, 48, 20};
}

fractus_status fractus_draw_projection_panel(fractus_framebuffer *fb, const fractus_font_library *fonts, const fractus_attractor_panel *panel,
    double rot_x, double rot_y, double rot_z)
{
    if (fractus_ui_draw_group_box(fb, fonts, LEFT + panel->offset_x, FRACTUS_PROJECTION_TOP, RIGHT + panel->offset_x,
            panel->bottom, 8, 0, "Proyección 3D") != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    draw_axes(fb, fonts, fractus_projection_box(panel->offset_x), rot_x, rot_y, rot_z);
    const char *labels[] = {"Ángulo X", "Ángulo Y", "Ángulo Z"};
    for (int i = 0; i < 3; ++i)
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, FRACTUS_ANGLE_LABEL_X + panel->offset_x,
                fractus_angle_bounds(i, panel->offset_x).y + 5, 0, labels[i]) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
    return FRACTUS_STATUS_OK;
}

static fractus_rect_i32 framing_bounds(const fractus_attractor_panel *panel, int i)
{
    return (fractus_rect_i32){LEFT + panel->offset_x + 10, panel->top + 16 + 24 * i, RIGHT - LEFT - 19, 21};
}

static fractus_rect_i32 limit_layout(const fractus_attractor_panel *panel, int index, fractus_ui_button buttons[2])
{
    int first = panel->error_in_footer ? 75 : 76;
    return fractus_ui_stepper_layout(RIGHT + panel->offset_x, panel->top + first + 26 * index, 60, buttons);
}

static void set_limit(fractus_attractor_panel *panel, int index, double value)
{
    fractus_rect_i32 rect = limit_layout(panel, index, NULL);
    (void)fractus_ui_numeric_field_init_float(&panel->limits[index], rect, value,
        -panel->range, panel->range, 3);
}

void fractus_attractor_panel_init(fractus_attractor_panel *panel, fractus_attractor_window window,
    int wide_range, fractus_flow_projection projection, int top, int bottom, int offset_x)
{
    panel->custom_angles[0] = 35;
    panel->custom_angles[1] = 45;
    panel->custom_angles[2] = 0;
    panel->offset_x = offset_x;
    panel->top = top;
    panel->bottom = bottom;
    panel->manual = window.enabled;
    panel->curve = 0;
    panel->terrain = 0;
    panel->tree = 0;
    panel->fern = 0;
    /* Short panels have no spare line below the four limits. */
    panel->error_in_footer = bottom - top < 282;
    panel->error = 0;
    panel->step = wide_range ? 1.0 : 0.1;
    panel->range = wide_range ? 999.0 : 5.0;
    if (!window.enabled) {
        window = (fractus_attractor_window){1, -1.5, 1.5, -0.5, 0.5};
        if (wide_range) {
            window = (fractus_attractor_window){1, -35, 35, -35, 35};
            if (projection == FRACTUS_FLOW_PROJECTION_XZ || projection == FRACTUS_FLOW_PROJECTION_YZ) {
                window.ymin = -5;
                window.ymax = 55;
            }
        }
    }
    const double values[] = {window.xmin, window.xmax, window.ymin, window.ymax};
    for (int i = 0; i < 4; ++i) set_limit(panel, i, values[i]);
}

size_t fractus_attractor_panel_options(const fractus_attractor_panel *panel, fractus_ui_menu_option *options)
{
    for (int i = 0; i < 2; ++i) options[i].bounds = framing_bounds(panel, i);
    if (!panel->manual) return 2;
    for (int i = 0; i < 4; ++i) {
        fractus_ui_button buttons[2];
        limit_layout(panel, i, buttons);
        options[2 + 2 * i].bounds = buttons[0].bounds;
        options[3 + 2 * i].bounds = buttons[1].bounds;
    }
    return FRACTUS_VIEW_CONTROLS;
}

void fractus_select_projection(fractus_attractor_panel *panel, fractus_flow_projection *current,
    fractus_flow_projection next, double *x, double *y, double *z)
{
    static const double planes[][3] = {
        [FRACTUS_FLOW_PROJECTION_XZ] = {0, 0, 0},
        [FRACTUS_FLOW_PROJECTION_XY] = {90, 0, 0},
        [FRACTUS_FLOW_PROJECTION_YZ] = {0, -90, 0}
    };
    if (*current == FRACTUS_FLOW_PROJECTION_CUSTOM) {
        panel->custom_angles[0] = *x;
        panel->custom_angles[1] = *y;
        panel->custom_angles[2] = *z;
    }
    const double *angles = next == FRACTUS_FLOW_PROJECTION_CUSTOM ? panel->custom_angles : planes[next];
    *x = angles[0];
    *y = angles[1];
    *z = angles[2];
    *current = next;
}

const char *fractus_projection_axes(fractus_flow_projection projection)
{
    switch (projection) {
    case FRACTUS_FLOW_PROJECTION_XY: return "XY";
    case FRACTUS_FLOW_PROJECTION_YZ: return "YZ";
    case FRACTUS_FLOW_PROJECTION_CUSTOM: return "UV";
    default: return "XZ";
    }
}

fractus_status fractus_attractor_panel_draw(fractus_attractor_panel *panel, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, int active,
    fractus_flow_projection projection, int *editing)
{
    fractus_ui_radio_option choices[] = {
        {framing_bounds(panel, 0), "Mostrar todo el atractor"},
        {framing_bounds(panel, 1), "Definir los límites de la vista"}
    };
    if (panel->terrain) choices[0].label = "Mostrar todo el terreno";
    if (panel->fern) choices[0].label = "Mostrar todo el helecho";
    if (panel->tree) choices[0].label = "Mostrar todo el modelo";
    if (panel->curve) choices[0].label = "Mostrar toda la curva";
    const char *axes = fractus_projection_axes(projection);
    char title[40];
    snprintf(title, sizeof(title), "Encuadre inicial (%c-%c)", axes[0], axes[1]);
    *editing = 0;
    const int frame_bottom = panel->fern ? panel->bottom : panel->error_in_footer ? panel->top + 182 : FRACTUS_PROJECTION_TOP - 8;
    const int note_y = frame_bottom - 10 - fonts->faces[FRACTUS_FONT_SMALL].glyph_height;
    if (fractus_ui_draw_group_box(fb, fonts, LEFT + panel->offset_x, panel->top, RIGHT + panel->offset_x, frame_bottom, 8u, 0u, title) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb, fonts, choices, 2, panel->manual, active) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    if (panel->error == 2) return fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + panel->offset_x + 10, note_y, 4u, "Revise los parámetros de la órbita.");
    if (projection == FRACTUS_FLOW_PROJECTION_CUSTOM && !panel->error &&
        fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + panel->offset_x + 10,
            note_y, 7u, "U y V son los ejes de la proyección 3D") != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    if (!panel->manual) return FRACTUS_STATUS_OK;
    for (int i = 0; i < 4; ++i) {
        fractus_ui_numeric_field *field = &panel->limits[i];
        fractus_ui_button buttons[2];
        limit_layout(panel, i, buttons);
        char label[32];
        (void)snprintf(label, sizeof(label), "%c %s", axes[i / 2], i % 2 ? "máx." : "mín.");
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + panel->offset_x + 10, field->bounds.y + 5, 0u, label) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_numeric_field(fb, fonts, field) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_button_list(fb, fonts, buttons, 2, active - (2 + 2 * i)) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
        if (ui->release_pending && ui->release_event.buttons.left) {
            if (field->editing) {
                double value;
                field->editing = 0;
                if (fractus_ui_numeric_field_get_float(field, &value) == FRACTUS_STATUS_OK) set_limit(panel, i, value);
            }
            if (fractus_ui_point_in_rect(ui->release_event.position, field->bounds)) {
                panel->error = 0;
                (void)fractus_ui_numeric_field_begin_edit(field);
            }
        } else if (field->editing) {
            int accepted = 0, discarded = 0;
            double value;
            (void)fractus_ui_numeric_field_handle_input(field, ui, fonts, &accepted, &discarded);
            if (accepted && fractus_ui_numeric_field_get_float(field, &value) == FRACTUS_STATUS_OK) set_limit(panel, i, value);
            *editing = accepted || discarded;
        }
    }
    if (panel->error && !panel->error_in_footer) {
        return fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + panel->offset_x + 10, note_y,
            4u, "Revise los límites. Mínimo < máximo.");
    }
    return FRACTUS_STATUS_OK;
}

void fractus_attractor_panel_action(fractus_attractor_panel *panel, int action)
{
    panel->error = 0;
    if (action < 2) {
        panel->manual = action;
        return;
    }
    int index = (action - 2) / 2;
    double value, other;
    if (fractus_ui_numeric_field_get_float(&panel->limits[index], &value) != FRACTUS_STATUS_OK ||
        fractus_ui_numeric_field_get_float(&panel->limits[index ^ 1], &other) != FRACTUS_STATUS_OK) {
        panel->error = 1;
        return;
    }
    double low = index % 2 ? other + panel->step : -panel->range;
    double high = index % 2 ? panel->range : other - panel->step;
    if (low > high) {
        panel->error = 1;
        return;
    }
    value += action % 2 ? panel->step : -panel->step;
    set_limit(panel, index, fractus_app_clamp_f64(value, low, high));
}

int fractus_attractor_panel_read(fractus_attractor_panel *panel, fractus_attractor_window *window)
{
    fractus_attractor_window next = {0};
    next.enabled = panel->manual;
    if (panel->manual) {
        double *limits[] = {&next.xmin, &next.xmax, &next.ymin, &next.ymax};
        for (int i = 0; i < 4; ++i) {
            if (fractus_ui_numeric_field_get_float(&panel->limits[i], limits[i]) != FRACTUS_STATUS_OK) {
                panel->error = 1;
                return 0;
            }
        }
        if (!fractus_attractor_window_valid(&next)) {
            panel->error = 1;
            return 0;
        }
    }
    panel->error = 0;
    *window = next;
    return 1;
}
