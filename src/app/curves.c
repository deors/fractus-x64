#include "app/curves.h"
#include "app/app.h"
#include <math.h>

typedef struct curve_spec {
    const char *button, *title, *unit;
    int initial, maximum, factor, multiplier, subtract;
} curve_spec;

/* Count = multiplier * factor^level - subtract. */
static const curve_spec models[FRACTUS_CURVE_COUNT] = {
    [FRACTUS_CURVE_KOCH] = {"Copo de Koch", "Parámetros del copo de nieve de Helge von Koch", "Segmentos", 4, FRACTUS_KOCH_MAX_LEVEL, 4, 3, 0},
    [FRACTUS_CURVE_TRIANGLE] = {"Triángulo Sierpinski", "Parámetros del triángulo de Waclaw Sierpinski", "Triángulos", 6, FRACTUS_TRIANGLE_MAX_LEVEL, 3, 1, 0},
    [FRACTUS_CURVE_CARPET] = {"Alfombra Sierpinski", "Parámetros de la alfombra de Waclaw Sierpinski", "Cuadrados", 4, FRACTUS_CARPET_MAX_LEVEL, 8, 1, 0},
    [FRACTUS_CURVE_DRAGON] = {"Dragón de Heighway", "Parámetros del dragón de John Heighway", "Segmentos", 12, FRACTUS_DRAGON_MAX_LEVEL, 2, 1, 0},
    [FRACTUS_CURVE_PEANO] = {"Peano", "Parámetros de la curva de Giuseppe Peano", "Segmentos", 3, FRACTUS_PEANO_MAX_LEVEL, 9, 1, 1},
    [FRACTUS_CURVE_HILBERT] = {"Hilbert 2D", "Parámetros de la curva de David Hilbert en 2D", "Segmentos", 5, FRACTUS_HILBERT_2D_MAX_LEVEL, 4, 1, 1},
    [FRACTUS_CURVE_HILBERT_3D] = {"Hilbert 3D", "Parámetros de la curva de David Hilbert en 3D", "Segmentos", 3, FRACTUS_HILBERT_3D_MAX_LEVEL, 8, 1, 1},
    [FRACTUS_CURVE_GOSPER] = {"Gosper", "Parámetros de la curva de Ralph William Gosper", "Segmentos", 4, FRACTUS_GOSPER_MAX_LEVEL, 7, 1, 0},
    [FRACTUS_CURVE_LEVY] = {"C de Lévy", "Parámetros de la curva C de Paul Lévy", "Segmentos", 12, FRACTUS_LEVY_MAX_LEVEL, 2, 1, 0}
};

const fractus_curve_drawing fractus_curve_drawings[FRACTUS_CURVE_COUNT] = {
    [FRACTUS_CURVE_KOCH] = {fractus_render_koch, FRACTUS_GRAPHIC_KIND_KOCH},
    [FRACTUS_CURVE_TRIANGLE] = {fractus_render_sierpinski_triangle, FRACTUS_GRAPHIC_KIND_SIERPINSKI_TRIANGLE},
    [FRACTUS_CURVE_CARPET] = {fractus_render_sierpinski_carpet, FRACTUS_GRAPHIC_KIND_SIERPINSKI_CARPET},
    [FRACTUS_CURVE_DRAGON] = {fractus_render_heighway_dragon, FRACTUS_GRAPHIC_KIND_HEIGHWAY_DRAGON},
    [FRACTUS_CURVE_PEANO] = {fractus_render_peano, FRACTUS_GRAPHIC_KIND_PEANO},
    [FRACTUS_CURVE_HILBERT] = {fractus_render_hilbert_2d, FRACTUS_GRAPHIC_KIND_HILBERT_2D},
    [FRACTUS_CURVE_HILBERT_3D] = {fractus_render_hilbert_3d, FRACTUS_GRAPHIC_KIND_HILBERT_3D},
    [FRACTUS_CURVE_GOSPER] = {fractus_render_gosper, FRACTUS_GRAPHIC_KIND_GOSPER},
    [FRACTUS_CURVE_LEVY] = {fractus_render_levy_c, FRACTUS_GRAPHIC_KIND_LEVY_C}
};

enum {
    WINDOW_HEIGHT = 371, WINDOW_TOP = (480 - WINDOW_HEIGHT + 1) / 2,
    WINDOW_BOTTOM = WINDOW_TOP + WINDOW_HEIGHT - 1,
    PANEL_TOP = WINDOW_TOP + 32, PANEL_BOTTOM = WINDOW_BOTTOM - 56,
    ACTION_Y = WINDOW_BOTTOM - 30,
    AXES_HEIGHT = 98, AXES_Y = PANEL_BOTTOM - 10 - AXES_HEIGHT,
    PROJECTION_Y = AXES_Y - 28, ANGLES_Y = AXES_Y + 2
};

static const fractus_rect_i32 axes = {149, AXES_Y, 104, AXES_HEIGHT};

static void init_angles(fractus_curve_dialog *d)
{
    for (int i = 0; i < 3; ++i)
        fractus_ui_numeric_field_init_float(&d->fields[2+i], (fractus_rect_i32){340, ANGLES_Y+26*i, 70, 20},
            d->draft.angles[i], -180, 180, 1);
}

static void select_curve(fractus_curve_dialog *d, fractus_curve_kind model)
{
    d->model = model;
    d->error = d->dragging = 0;
    d->draft = d->saved[model];
    if (!d->draft.level) {
        d->draft.level = models[model].initial;
        d->draft.width = 1;
        d->draft.projection = FRACTUS_FLOW_PROJECTION_XY;
        if (model == FRACTUS_CURVE_HILBERT_3D) {
            d->draft.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            d->draft.angles[0] = -35.3;
            d->draft.angles[1] = 45;
        }
    }
    fractus_ui_numeric_field_init_int(&d->fields[0], fractus_ui_stepper_layout(420, PANEL_TOP + 16, 60, NULL),
        d->draft.level, 1, models[model].maximum);
    fractus_ui_numeric_field_init_int(&d->fields[1], fractus_ui_stepper_layout(420, PANEL_TOP + 42, 60, NULL), d->draft.width, 1, 10);
    init_angles(d);
    fractus_attractor_window window = d->draft.window;
    if (!window.enabled) window = (fractus_attractor_window){1,-1,1,-1,1};
    fractus_attractor_panel_init(&d->panel, window, 0, d->draft.projection, PANEL_TOP, PANEL_BOTTOM);
    d->panel.manual = d->draft.window.enabled;
    d->panel.curve = 1;
}

static double wrap_angle(double a)
{
    return a - 360 * floor((a + 180) / 360);
}

static int rotate_axes(fractus_curve_dialog *d, fractus_ui_context *ui)
{
    if (ui->press_pending && fractus_ui_point_in_rect(ui->press_event.position, axes)) {
        d->dragging = ui->press_event.buttons.right ? 2 : 1;
        d->origin = ui->press_event.position;
        memcpy(d->start, d->draft.angles, sizeof(d->start));
        d->draft.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
        ui->active_menu_valid = 0;
    }
    if (!d->dragging) return 0;
    if (!ui->buttons_down.left && !ui->buttons_down.right) {
        d->dragging = 0;
        return 1;
    }
    double dx = (ui->pointer_position.x - d->origin.x) * 1.5;
    double dy = (ui->pointer_position.y - d->origin.y) * 1.5;
    if (d->dragging == 1) {
        d->draft.angles[0] = wrap_angle(d->start[0] - dy);
        d->draft.angles[1] = wrap_angle(d->start[1] + dx);
    } else {
        d->draft.angles[2] = wrap_angle(d->start[2] + dx);
    }
    init_angles(d);
    return 1;
}

static int read_fields(fractus_curve_dialog *d)
{
    if (fractus_ui_numeric_field_get_int(&d->fields[0], &d->draft.level) != FRACTUS_STATUS_OK ||
        fractus_ui_numeric_field_get_int(&d->fields[1], &d->draft.width) != FRACTUS_STATUS_OK) return 0;
    if (!d->fields[0].editing)
        fractus_ui_numeric_field_init_int(&d->fields[0], d->fields[0].bounds, d->draft.level, 1, models[d->model].maximum);
    if (!d->fields[1].editing)
        fractus_ui_numeric_field_init_int(&d->fields[1], d->fields[1].bounds, d->draft.width, 1, 10);
    if (d->model == FRACTUS_CURVE_HILBERT_3D) {
        for (int i = 0; i < 3; ++i) {
            double angle;
            if (fractus_ui_numeric_field_get_float(&d->fields[i+2], &angle) != FRACTUS_STATUS_OK) return 0;
            if (angle != d->draft.angles[i]) d->draft.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            d->draft.angles[i] = angle;
            if (!d->fields[i+2].editing)
                fractus_ui_numeric_field_init_float(&d->fields[i+2], d->fields[i+2].bounds, angle, -180, 180, 1);
        }
    }
    return 1;
}

static fractus_status draw_settings(fractus_curve_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, const fractus_ui_radio_option projection[4], int active)
{
    const curve_spec *model = &models[d->model];
    char level[48], detail[64];
    snprintf(level, sizeof(level), "Nivel de detalle (1-%d)", model->maximum);
    uint64_t count = model->multiplier;
    for (int i = 0; i < d->draft.level; ++i) count *= model->factor;
    char digits[32];
    int length = snprintf(digits, sizeof(digits), "%llu", (unsigned long long)(count - model->subtract));
    int pos = snprintf(detail, sizeof(detail), "%s: ", model->unit);
    for (int i = 0; i < length; ++i) {
        if (i && (length - i) % 3 == 0) detail[pos++] = '.';
        detail[pos++] = digits[i];
    }
    detail[pos] = '\0';
    const char *labels[] = {level, "Grosor en píxeles (1-10)", "Ángulo X", "Ángulo Y", "Ángulo Z"};
    int spatial = d->model == FRACTUS_CURVE_HILBERT_3D;
    int top = PANEL_TOP + 100 - d->draft.width / 2;
    if (fractus_ui_draw_group_box(fb, fonts, 139, PANEL_TOP, 420, PANEL_BOTTOM, 8, 0, model->title) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, 149, PANEL_TOP + 95, 0, "Muestra del trazo") != FRACTUS_STATUS_OK ||
        fractus_ui_fill_edges(fb, 280, top, 409, top + d->draft.width - 1, 0, 0) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, 149, PANEL_TOP + 70, 7, detail) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    for (int i = 0; i < (spatial ? 5 : 2); ++i) {
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, i < 2 ? 149 : 266,
                d->fields[i].bounds.y + 5, 0, labels[i]) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_numeric_field(fb, fonts, &d->fields[i]) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
    }
    if (spatial) {
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, 149, PROJECTION_Y + 5, 0, "Proyección") != FRACTUS_STATUS_OK ||
            fractus_ui_draw_radio_list(fb, fonts, projection, 4, d->draft.projection, active) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
        fractus_app_draw_3d_axes(fb, fonts, axes, d->draft.angles[0], d->draft.angles[1], d->draft.angles[2],
            d->draft.projection == FRACTUS_FLOW_PROJECTION_CUSTOM);
    }
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_curves(fractus_curve_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view)
{
    enum { APPLY, CANCEL, STEPS, PROJECTION = STEPS + 4 };
    int configuring = *view == FRACTUS_APP_VIEW_CURVES_CONFIG;
    int spatial = configuring && d->model == FRACTUS_CURVE_HILBERT_3D;
    fractus_ui_button buttons[PROJECTION] = {
        {FRACTUS_APP_RECT(210,ACTION_Y,310,ACTION_Y+20), 8, configuring ? 0 : 7, "Dibujar"},
        {FRACTUS_APP_RECT(330,ACTION_Y,430,ACTION_Y+20), 0, 15, "Cancelar"}
    };
    fractus_ui_button choices[FRACTUS_CURVE_COUNT];
    fractus_ui_radio_option projection[4];
    fractus_ui_menu_option options[PROJECTION + FRACTUS_CURVE_COUNT + FRACTUS_VIEW_CONTROLS];
    for (int i = 0; i < FRACTUS_CURVE_COUNT; ++i) {
        int y = PANEL_TOP + 12 + i * 24;
        choices[i] = (fractus_ui_button){FRACTUS_APP_RECT(27,y,125,y+20), 8,
            configuring && (int)d->model != i ? 7 : 0, models[i].button};
    }
    int nbuttons = configuring ? PROJECTION : STEPS;
    if (configuring) {
        for (int i = 0; i < 2; ++i)
            fractus_ui_stepper_layout(420, d->fields[i].bounds.y, 60, &buttons[STEPS + 2*i]);
    }
    fractus_app_build_options_from_entries(options, buttons, nbuttons);
    int panel = PROJECTION + (spatial ? 4 : 0);
    int total = nbuttons;
    if (configuring) {
        if (spatial) {
            for (int i = 0; i < 4; ++i) {
                projection[i] = fractus_projection_options[i];
                projection[i].bounds.y = PROJECTION_Y;
                options[PROJECTION+i].bounds = projection[i].bounds;
            }
        }
        total = panel + (int)fractus_attractor_panel_options(&d->panel, options + panel);
        options[total++].bounds = choices[d->model].bounds;
    } else {
        fractus_app_build_options_from_entries(options + total, choices, FRACTUS_CURVE_COUNT);
        total += FRACTUS_CURVE_COUNT;
    }
    int active = fractus_ui_active_menu_index(ui, options, total);
    int marked = configuring ? (int)d->model : (active >= STEPS ? active - STEPS : -1);
    if (fractus_app_render_main_menu(fb, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(fb, 16, WINDOW_TOP, 623, WINDOW_BOTTOM) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(fb, fonts, FRACTUS_FONT_ARIAL, 320, WINDOW_TOP + 4, 15, "Curvas fractales sencillas") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb, fonts, 21, PANEL_TOP, 131, PANEL_BOTTOM, 8, 0, "Tipo de curva") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb, fonts, choices, FRACTUS_CURVE_COUNT, marked) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb, fonts, buttons, nbuttons, active < nbuttons && (configuring || active != APPLY) ? active : -1) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    const char *tip = !configuring ? "Selecciona la curva que quieres configurar." :
        d->error ? "Revisa los valores de los parámetros." :
        spatial ? "Arrastra los ejes para girar la vista. Usa el botón derecho para girar sobre Z." :
        "En el dibujo, usa la rueda para ampliar y arrastra con el botón derecho para desplazar.";
    if (fractus_ui_draw_text_centered(fb, fonts, FRACTUS_FONT_SMALL, 320, PANEL_BOTTOM + 8,
            configuring && d->error ? 4 : 0, tip) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;

    if (configuring) {
        int editing = 0;
        if (draw_settings(d, fb, fonts, projection, active >= PROJECTION && active < panel ? active - PROJECTION : -1) != FRACTUS_STATUS_OK ||
            fractus_attractor_panel_draw(&d->panel, fb, fonts, ui, active - panel,
                d->draft.projection, &editing) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
        if (editing || (spatial && rotate_axes(d, ui))) return FRACTUS_STATUS_OK;
        for (int i = 0; i < (spatial ? 5 : 2); ++i) {
            fractus_ui_numeric_field *field = &d->fields[i];
            if (ui->release_pending && ui->release_event.buttons.left) {
                field->editing = 0;
                if (fractus_ui_point_in_rect(ui->release_event.position, field->bounds))
                    fractus_ui_numeric_field_begin_edit(field);
            } else if (field->editing) {
                int accepted = 0, cancelled = 0;
                fractus_ui_numeric_field_handle_input(field, ui, fonts, &accepted, &cancelled);
                if (accepted || cancelled) {
                    d->error = !read_fields(d);
                    return FRACTUS_STATUS_OK;
                }
            }
        }
        if (ui->release_pending && ui->release_event.buttons.left) d->error = !read_fields(d);
    }
    int selected, cancelled;
    if (!fractus_ui_menu(ui, options, total, &selected, &cancelled)) return FRACTUS_STATUS_OK;
    if (cancelled || selected == CANCEL || (configuring && selected == total - 1)) {
        *view = configuring ? FRACTUS_APP_VIEW_CURVES_MENU : FRACTUS_APP_VIEW_MAIN_MENU;
    } else if (!configuring) {
        if (selected >= STEPS && selected < total) {
            select_curve(d, (fractus_curve_kind)(selected - STEPS));
            *view = FRACTUS_APP_VIEW_CURVES_CONFIG;
        }
    } else if (selected == APPLY) {
        if (!d->error && fractus_attractor_panel_read(&d->panel, &d->draft.window)) {
            d->saved[d->model] = d->draft;
            *view = FRACTUS_APP_VIEW_CURVE;
        }
    } else if (selected >= panel) {
        fractus_attractor_panel_action(&d->panel, selected - panel);
    } else if (selected >= PROJECTION) {
        static const double angles[][3] = {{0,0,0}, {90,0,0}, {0,-90,0}, {-35.3,45,0}};
        int index = selected - PROJECTION;
        d->draft.projection = (fractus_flow_projection)index;
        memcpy(d->draft.angles, angles[index], sizeof(d->draft.angles));
        init_angles(d);
    } else if (selected >= STEPS && !d->error) {
        int index = (selected - STEPS) / 2;
        int32_t *value = index ? &d->draft.width : &d->draft.level;
        int maximum = index ? 10 : models[d->model].maximum;
        *value = fractus_app_clamp_i32(*value + (selected % 2 ? 1 : -1), 1, maximum);
        fractus_ui_numeric_field_init_int(&d->fields[index], d->fields[index].bounds, *value, 1, maximum);
    }
    return FRACTUS_STATUS_OK;
}
