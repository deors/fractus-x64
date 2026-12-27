#include "app/attractor_view.h"
#include <stdio.h>

enum { LEFT = 428, TOP = 87, RIGHT = 618, BOTTOM = 369 };

static const fractus_ui_radio_option framing[] = {
    {FRACTUS_APP_RECT(LEFT + 10, TOP + 16, RIGHT - 10, TOP + 36), "Mostrar todo el atractor"},
    {FRACTUS_APP_RECT(LEFT + 10, TOP + 40, RIGHT - 10, TOP + 60), "Definir los límites de la vista"}
};

static void set_limit(fractus_attractor_panel *panel, int index, double value)
{
    fractus_rect_i32 rect = {LEFT + 62, TOP + 76 + 26 * index, 60, 20};
    (void)fractus_ui_numeric_field_init_float(&panel->limits[index], rect, value,
        -panel->range, panel->range, 3);
}

void fractus_attractor_panel_init(fractus_attractor_panel *panel, fractus_attractor_window window,
    int lorenz, fractus_lorenz_projection projection)
{
    panel->manual = window.enabled;
    panel->error = 0;
    panel->step = lorenz ? 1.0 : 0.1;
    panel->range = lorenz ? 999.0 : 5.0;
    if (!window.enabled) {
        window = (fractus_attractor_window){1, -1.5, 1.5, -0.5, 0.5};
        if (lorenz) {
            window = (fractus_attractor_window){1, -35, 35, -35, 35};
            if (projection == FRACTUS_LORENZ_PROJECTION_XZ || projection == FRACTUS_LORENZ_PROJECTION_YZ) {
                window.ymin = -5;
                window.ymax = 55;
            }
        }
    }
    const double values[] = {window.xmin, window.xmax, window.ymin, window.ymax};
    for (int i = 0; i < 4; ++i) set_limit(panel, i, values[i]);
}

static fractus_ui_button step_button(const fractus_attractor_panel *panel, int i)
{
    int32_t x = LEFT + 127 + (i % 2) * 29;
    int32_t y = panel->limits[i / 2].bounds.y;
    return (fractus_ui_button){FRACTUS_APP_RECT(x, y, x + 24, y + 20), 8u, 0u, i % 2 ? "+" : "-"};
}

size_t fractus_attractor_panel_options(const fractus_attractor_panel *panel, fractus_ui_menu_option *options)
{
    for (int i = 0; i < 2; ++i) options[i].bounds = framing[i].bounds;
    if (!panel->manual) return 2;
    for (int i = 0; i < 8; ++i) options[i + 2].bounds = step_button(panel, i).bounds;
    return FRACTUS_VIEW_CONTROLS;
}

const char *fractus_projection_axes(fractus_lorenz_projection projection)
{
    switch (projection) {
    case FRACTUS_LORENZ_PROJECTION_XY: return "XY";
    case FRACTUS_LORENZ_PROJECTION_YZ: return "YZ";
    case FRACTUS_LORENZ_PROJECTION_CUSTOM: return "UV";
    default: return "XZ";
    }
}

fractus_status fractus_attractor_panel_draw(fractus_attractor_panel *panel, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, int active,
    fractus_lorenz_projection projection, int *editing)
{
    const char *axes = fractus_projection_axes(projection);
    char title[40];
    snprintf(title, sizeof(title), "Encuadre inicial (%c-%c)", axes[0], axes[1]);
    *editing = 0;
    if (fractus_ui_draw_group_box(fb, fonts, LEFT, TOP, RIGHT, TOP + 214 - 8, 8u, 0u, title) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb, fonts, LEFT, TOP + 214, RIGHT, BOTTOM, 8u, 0u, "Zoom en el dibujo") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + 10, TOP + 229, 0u,
            "Rueda para acercar o alejar") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + 10, TOP + 247, 0u,
            "S y dos clics para ampliar una zona") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + 10, TOP + 265, 0u,
            "X y Z para recorrer la historia del zoom") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb, fonts, framing, 2, panel->manual, active) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    if (panel->error == 2) return fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + 10, TOP + 185, 4u, "Revise los parámetros de la órbita.");
    if (projection == FRACTUS_LORENZ_PROJECTION_CUSTOM && !panel->error &&
        fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + 10,
            TOP + 185, 7u, "U y V son los ejes de la proyección 3D") != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    if (!panel->manual) return FRACTUS_STATUS_OK;
    for (int i = 0; i < 4; ++i) {
        fractus_ui_numeric_field *field = &panel->limits[i];
        char label[32];
        (void)snprintf(label, sizeof(label), "%c %s", axes[i / 2], i % 2 ? "máx." : "mín.");
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + 10, field->bounds.y + 5, 0u, label) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_numeric_field(fb, fonts, field) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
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
    for (int i = 0; i < 8; ++i) {
        fractus_ui_button button = step_button(panel, i);
        if (fractus_ui_draw_button(fb, fonts, &button, active == i + 2) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
    }
    if (panel->error) {
        return fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, LEFT + 10, TOP + 185,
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
