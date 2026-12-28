#include "app/attractors.h"
#include "app/files.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int32_t attractor_x0 = 16;
static const int32_t attractor_y0 = 55;

typedef struct attractor_dialog {
    const char *title;
    const fractus_app_attractor_method *methods;
    size_t count;
} attractor_dialog;

static const fractus_app_attractor_method methods_3d[] = {
    FRACTUS_APP_ATTRACTOR_METHOD_LORENZ,
    FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER,
    FRACTUS_APP_ATTRACTOR_METHOD_AIZAWA,
    FRACTUS_APP_ATTRACTOR_METHOD_THOMAS,
    FRACTUS_APP_ATTRACTOR_METHOD_HALVORSEN,
    FRACTUS_APP_ATTRACTOR_METHOD_CHUA,
    FRACTUS_APP_ATTRACTOR_METHOD_DUFFING_3D,
    FRACTUS_APP_ATTRACTOR_METHOD_CHEN,
    FRACTUS_APP_ATTRACTOR_METHOD_DADRAS,
    FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F
};
static const attractor_dialog dialog_3d = {
    "Atractores 3D", methods_3d, FRACTUS_APP_ARRAY_COUNT(methods_3d)
};

static const fractus_app_attractor_method methods_2d[] = {
    FRACTUS_APP_ATTRACTOR_METHOD_HENON,
    FRACTUS_APP_ATTRACTOR_METHOD_IKEDA,
    FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA,
    FRACTUS_APP_ATTRACTOR_METHOD_PETER_DE_JONG,
    FRACTUS_APP_ATTRACTOR_METHOD_PICKOVER,
    FRACTUS_APP_ATTRACTOR_METHOD_TINKERBELL,
    FRACTUS_APP_ATTRACTOR_METHOD_SVENSSON,
    FRACTUS_APP_ATTRACTOR_METHOD_LOZI,
    FRACTUS_APP_ATTRACTOR_METHOD_DUFFING,
    FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY
};
static const attractor_dialog dialog_2d = {
    "Atractores 2D", methods_2d, FRACTUS_APP_ARRAY_COUNT(methods_2d)
};

static fractus_rect_i32 method_bounds(size_t row)
{
    int32_t top = attractor_y0 + 44 + 24 * (int32_t)row;
    return (fractus_rect_i32)FRACTUS_APP_RECT(attractor_x0 + 11, top, attractor_x0 + 109, top + 20);
}

static fractus_rect_i32 selected_bounds(const attractor_dialog *dialog, fractus_app_attractor_method method)
{
    for (size_t i = 0; i < dialog->count; ++i)
        if (dialog->methods[i] == method) return method_bounds(i);
    return (fractus_rect_i32){0};
}

const char *fractus_app_attractor_method_name(fractus_app_attractor_method method)
{
    switch (method) {
    case FRACTUS_APP_ATTRACTOR_METHOD_LORENZ:
        return "Edward N. Lorenz";
    case FRACTUS_APP_ATTRACTOR_METHOD_HENON:
        return "Michel Hénon";
    case FRACTUS_APP_ATTRACTOR_METHOD_DADRAS:
        return "Sara Dadras";
    case FRACTUS_APP_ATTRACTOR_METHOD_CHEN:
        return "Guanrong Chen";
    case FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER:
        return "Otto E. Roessler";
    case FRACTUS_APP_ATTRACTOR_METHOD_IKEDA:
        return "Kensuke Ikeda";
    case FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA:
        return "Igor Gumowski y Christian Mira";
    case FRACTUS_APP_ATTRACTOR_METHOD_AIZAWA:
        return "Yoji Aizawa";
    case FRACTUS_APP_ATTRACTOR_METHOD_PETER_DE_JONG:
        return "Peter de Jong";
    case FRACTUS_APP_ATTRACTOR_METHOD_PICKOVER:
        return "Clifford A. Pickover";
    case FRACTUS_APP_ATTRACTOR_METHOD_TINKERBELL:
        return "Tinkerbell";
    case FRACTUS_APP_ATTRACTOR_METHOD_CHUA:
        return "Leon O. Chua";
    case FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F:
        return "Julien C. Sprott (Caso F)";
    case FRACTUS_APP_ATTRACTOR_METHOD_HALVORSEN:
        return "Arne Dehli Halvorsen";
    case FRACTUS_APP_ATTRACTOR_METHOD_THOMAS:
        return "René Thomas";
    case FRACTUS_APP_ATTRACTOR_METHOD_LOZI:
        return "René Lozi";
    case FRACTUS_APP_ATTRACTOR_METHOD_DUFFING_3D:
    case FRACTUS_APP_ATTRACTOR_METHOD_DUFFING:
        return "Georg Duffing";
    case FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY:
        return "Michael Field y Martin Golubitsky";
    case FRACTUS_APP_ATTRACTOR_METHOD_SVENSSON:
        return "Johnny Svensson";
    case FRACTUS_APP_ATTRACTOR_METHOD_NONE:
    case FRACTUS_APP_ATTRACTOR_METHOD_COUNT:
    default:
        return "";
    }
}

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

static void fractus_app_draw_3d_axes(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_rect_i32 box,
    double rot_x,
    double rot_y,
    double rot_z,
    int is_active)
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

    /* 2. Proyeccion 3D de las lineas de los ejes */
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
    if (lbl_y > box.y + box.height - 18) lbl_y = box.y + box.height - 18;
    (void)fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, lbl_x, lbl_y, 12u, "X");

    /* Eje Y */
    fractus_flow_project_point_3d(0.0, L_label, 0.0, rot_x, rot_y, rot_z, &lx, &ly);
    lbl_x = cx + (int32_t)(lx + (lx >= 0.0 ? 0.5 : -0.5)) - 2;
    lbl_y = cy - (int32_t)(ly + (ly >= 0.0 ? 0.5 : -0.5)) - 4;
    if (lbl_x < box.x + 3) lbl_x = box.x + 3;
    if (lbl_x > box.x + box.width - 9) lbl_x = box.x + box.width - 9;
    if (lbl_y < box.y + 3) lbl_y = box.y + 3;
    if (lbl_y > box.y + box.height - 18) lbl_y = box.y + box.height - 18;
    (void)fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, lbl_x, lbl_y, 10u, "Y");

    /* Eje Z */
    fractus_flow_project_point_3d(0.0, 0.0, L_label, rot_x, rot_y, rot_z, &lx, &ly);
    lbl_x = cx + (int32_t)(lx + (lx >= 0.0 ? 0.5 : -0.5)) - 2;
    lbl_y = cy - (int32_t)(ly + (ly >= 0.0 ? 0.5 : -0.5)) - 4;
    if (lbl_x < box.x + 3) lbl_x = box.x + 3;
    if (lbl_x > box.x + box.width - 9) lbl_x = box.x + box.width - 9;
    if (lbl_y < box.y + 3) lbl_y = box.y + 3;
    if (lbl_y > box.y + box.height - 18) lbl_y = box.y + box.height - 18;
    (void)fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, lbl_x, lbl_y, 11u, "Z");

    /* 7. Texto en la esquina inferior */
    (void)fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, cx, box.y + box.height - 13, is_active ? 0u : 7u, "Proyeccion 3D");
}

void fractus_app_init_flow_fields(
    fractus_app_flow_fields *fields,
    double sigma,
    double rho,
    double beta,
    double dt,
    uint32_t iterations,
    double rot_x,
    double rot_y,
    double rot_z)
{
    const int32_t x0 = attractor_x0;
    const int32_t y0 = attractor_y0;

    if (fields == NULL) {
        return;
    }

    (void)fractus_ui_numeric_field_init_float(&fields->sigma, (fractus_rect_i32){x0 + 264, y0 + 48, 60, 20}, sigma, fields->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 0.10, fields->kind == FRACTUS_FLOW_ROSSLER ? 1.0 : 50.00, 2);
    (void)fractus_ui_numeric_field_init_float(&fields->rho, (fractus_rect_i32){x0 + 264, y0 + 74, 60, 20}, rho, fields->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 0.10, fields->kind == FRACTUS_FLOW_ROSSLER ? 1.0 : 100.00, 2);
    (void)fractus_ui_numeric_field_init_float(&fields->beta, (fractus_rect_i32){x0 + 264, y0 + 100, 60, 20}, beta, 0.10, fields->kind == FRACTUS_FLOW_CHEN ? 50.00 : 20.00, 2);
    (void)fractus_ui_numeric_field_init_float(&fields->dt, (fractus_rect_i32){x0 + 264, y0 + 126, 60, 20}, dt, 0.001, 0.100, 3);
    (void)fractus_ui_numeric_field_init_int(&fields->iterations, (fractus_rect_i32){x0 + 264, y0 + 152, 60, 20}, (int32_t)iterations, 1000, 99999);
    if (fields->kind == FRACTUS_FLOW_CHUA) {
        fields->beta.bounds = (fractus_rect_i32){0};
        fields->dt.bounds.y -= 26;
        fields->iterations.bounds.y -= 26;
        (void)fractus_ui_numeric_field_init_float(&fields->sigma,
            (fractus_rect_i32){x0 + 264, y0 + 48, 60, 20}, sigma, 14, 16, 2);
        (void)fractus_ui_numeric_field_init_float(&fields->rho,
            (fractus_rect_i32){x0 + 264, y0 + 74, 60, 20}, rho, 27, 32, 2);
    }
    if (fields->kind == FRACTUS_FLOW_HALVORSEN || fields->kind == FRACTUS_FLOW_SPROTT_F) {
        fields->rho.bounds = fields->beta.bounds = (fractus_rect_i32){0};
        (void)fractus_ui_numeric_field_init_float(&fields->sigma,
            (fractus_rect_i32){x0 + 264, y0 + 48, 60, 20}, sigma,
            fields->kind == FRACTUS_FLOW_SPROTT_F ? 0.10 : 1.30, fields->kind == FRACTUS_FLOW_SPROTT_F ? 0.51 : 2.00, 2);
    }
    if (fields->kind == FRACTUS_FLOW_THOMAS) {
        fields->sigma.bounds = fields->beta.bounds = (fractus_rect_i32){0};
        (void)fractus_ui_numeric_field_init_float(&fields->rho,
            (fractus_rect_i32){x0 + 244, y0 + 48, 80, 20}, rho, 0.001, 1.0, 6);
    }
    if (fields->kind == FRACTUS_FLOW_THOMAS || fields->kind == FRACTUS_FLOW_HALVORSEN || fields->kind == FRACTUS_FLOW_SPROTT_F) {
        fields->dt.bounds.y -= 52;
        fields->iterations.bounds.y -= 52;
    }
    (void)fractus_ui_numeric_field_init_float(&fields->rot_x, (fractus_rect_i32){x0 + 324, y0 + 208, 70, 20}, rot_x, -180.0, 180.0, 1);
    (void)fractus_ui_numeric_field_init_float(&fields->rot_y, (fractus_rect_i32){x0 + 324, y0 + 234, 70, 20}, rot_y, -180.0, 180.0, 1);
    (void)fractus_ui_numeric_field_init_float(&fields->rot_z, (fractus_rect_i32){x0 + 324, y0 + 260, 70, 20}, rot_z, -180.0, 180.0, 1);
}

static size_t fractus_app_build_flow_config_entries(
    fractus_app_menu_entry *entries,
    size_t capacity)
{
    const int32_t x0 = attractor_x0;
    const int32_t y0 = attractor_y0;
    const fractus_app_menu_entry controls[] = {
        {FRACTUS_APP_RECT(x0 + 329, y0 + 48, x0 + 359, y0 + 68), 8u, 0u, "-"},
        {FRACTUS_APP_RECT(x0 + 364, y0 + 48, x0 + 394, y0 + 68), 8u, 0u, "+"},
        {FRACTUS_APP_RECT(x0 + 329, y0 + 74, x0 + 359, y0 + 94), 8u, 0u, "-"},
        {FRACTUS_APP_RECT(x0 + 364, y0 + 74, x0 + 394, y0 + 94), 8u, 0u, "+"},
        {FRACTUS_APP_RECT(x0 + 329, y0 + 100, x0 + 359, y0 + 120), 8u, 0u, "-"},
        {FRACTUS_APP_RECT(x0 + 364, y0 + 100, x0 + 394, y0 + 120), 8u, 0u, "+"},
        {FRACTUS_APP_RECT(x0 + 329, y0 + 126, x0 + 359, y0 + 146), 8u, 0u, "-"},
        {FRACTUS_APP_RECT(x0 + 364, y0 + 126, x0 + 394, y0 + 146), 8u, 0u, "+"},
        {FRACTUS_APP_RECT(x0 + 329, y0 + 152, x0 + 359, y0 + 172), 8u, 0u, "-"},
        {FRACTUS_APP_RECT(x0 + 364, y0 + 152, x0 + 394, y0 + 172), 8u, 0u, "+"},
        {FRACTUS_APP_RECT(x0 + 224, y0 + 178, x0 + 264, y0 + 198), 8u, 0u, "X-Z"},
        {FRACTUS_APP_RECT(x0 + 267, y0 + 178, x0 + 307, y0 + 198), 8u, 0u, "X-Y"},
        {FRACTUS_APP_RECT(x0 + 310, y0 + 178, x0 + 350, y0 + 198), 8u, 0u, "Y-Z"},
        {FRACTUS_APP_RECT(x0 + 354, y0 + 178, x0 + 394, y0 + 198), 8u, 0u, "3D"},
        {FRACTUS_APP_RECT(x0 + 194, y0 + 340, x0 + 294, y0 + 360), 8u, 0u, "Dibujar"},
        {FRACTUS_APP_RECT(x0 + 314, y0 + 340, x0 + 414, y0 + 360), 0u, 15u, "Cancelar"}
    };

    return fractus_app_copy_control_entries(
        entries,
        capacity,
        controls,
        FRACTUS_APP_ARRAY_COUNT(controls));
}

static fractus_status fractus_app_render_attractors_base(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const attractor_dialog *dialog,
    fractus_app_attractor_method selected_method,
    int active_index)
{
    const int32_t x0 = attractor_x0;
    const int32_t y0 = attractor_y0;
    int is_config_view = selected_method != FRACTUS_APP_ATTRACTOR_METHOD_NONE;

    if (framebuffer == NULL || fonts == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_app_render_main_menu(framebuffer, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, x0, y0, x0 + 607, y0 + 370) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, x0 + 304, y0 + 4, 15u, dialog->title) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(framebuffer, fonts, x0 + 5, y0 + 32, x0 + 115, y0 + 314, 8u, 0u, "Tipo de atractor") != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (is_config_view) {
        char title[80];
        snprintf(title, sizeof(title), "Parámetros del atractor de %s",
            fractus_app_attractor_method_name(selected_method));
        if (fractus_ui_draw_group_box(framebuffer, fonts, x0 + 123, y0 + 32, x0 + 404, y0 + 314,
                8u, 0u, title) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL,
                x0 + 304, y0 + 322, 0u, selected_method == FRACTUS_APP_ATTRACTOR_METHOD_DUFFING ?
                "Pulsa A en el dibujo para activar o desactivar la estela. En la sección de Poincaré, P para animar o pausar la fase." :
                "Pulsa A en el dibujo para activar o desactivar la estela.") != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    for (size_t i = 0; i < dialog->count; ++i) {
        fractus_app_attractor_method method = dialog->methods[i];
        int draw_active = is_config_view ? method == selected_method : active_index == (int)i;
        fractus_app_menu_entry entry = {method_bounds(i), 8u, is_config_view && !draw_active ? 7u : 0u,
            method == FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY ? "Field-Golubitsky" :
            method == FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA ? "I. Gumowski y C. Mira" :
            method == FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F ? "Julien C. Sprott (F)" :
            fractus_app_attractor_method_name(method)};

        if (fractus_ui_draw_button(framebuffer, fonts, &entry, draw_active) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_app_render_attractors_menu(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const attractor_dialog *dialog,
    int active_index)
{
    const int32_t x0 = attractor_x0;
    const int32_t y0 = attractor_y0;
    static const fractus_app_menu_entry action_buttons[] = {
        {FRACTUS_APP_RECT(attractor_x0 + 194, attractor_y0 + 340, attractor_x0 + 294, attractor_y0 + 360), 8u, 7u, "Dibujar"},
        {FRACTUS_APP_RECT(attractor_x0 + 314, attractor_y0 + 340, attractor_x0 + 414, attractor_y0 + 360), 0u, 15u, "Cancelar"}
    };
    uint32_t i;
    const size_t method_count = dialog->count;

    if (framebuffer == NULL || fonts == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_app_render_attractors_base(
            framebuffer,
            fonts,
            dialog,
            FRACTUS_APP_ATTRACTOR_METHOD_NONE,
            active_index) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }


    for (i = 0u; i < FRACTUS_APP_ARRAY_COUNT(action_buttons); ++i) {
        fractus_app_menu_entry entry = action_buttons[i];
        int draw_active = (i == 1u && active_index == (int)(method_count + 1u));

        if (fractus_ui_draw_button(framebuffer, fonts, &entry, draw_active) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (fractus_ui_draw_text_centered(
            framebuffer,
            fonts,
            FRACTUS_FONT_SMALL,
            x0 + 304,
            y0 + 322,
            0u,
            "Selecciona el tipo de atractor del que se quiere generar el dibujo.") != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

static int map_exponent(uint64_t points)
{
    int exponent = 0;
    while (points >= 10) {
        points /= 10;
        ++exponent;
    }
    return exponent;
}

static int read_map_exponent(const fractus_ui_numeric_field *field)
{
    char *end;
    long value = strtol(field->text, &end, 10);
    if (*end || value < FRACTUS_MAP_MIN_EXPONENT || value > FRACTUS_MAP_MAX_EXPONENT) {
        return 0;
    }
    return (int)value;
}

static int map_exponent_row(fractus_map_kind kind)
{
    if (kind == FRACTUS_MAP_FIELD_GOLUBITSKY) return 6;
    if (fractus_map_has_at_least_four_coefficients(kind)) return 4;
    return kind == FRACTUS_MAP_GUMOWSKI_MIRA ? 3 : 2;
}

static const double duffing_min[] = {0, 0, 0.5, -2};
static const double duffing_max[] = {1, 2, 2, 2};

static void init_map_field(fractus_ui_numeric_field *field, int index, double value, fractus_map_kind kind)
{
    fractus_rect_i32 rect = {attractor_x0 + 264, attractor_y0 + 48 + 26 * index, 60, 20};
    if (kind == FRACTUS_MAP_DUFFING && index == 5) {
        rect.y = attractor_y0 + 260;
        (void)fractus_ui_numeric_field_init_float(field, rect, value, 0, 360, 2);
    } else if (index == map_exponent_row(kind)) {
        (void)fractus_ui_numeric_field_init_int(field, rect, (int32_t)value,
            FRACTUS_MAP_MIN_EXPONENT, FRACTUS_MAP_MAX_EXPONENT);
    } else if (kind == FRACTUS_MAP_DUFFING) {
        (void)fractus_ui_numeric_field_init_float(field, rect, value, duffing_min[index], duffing_max[index], 4);
    } else if (kind == FRACTUS_MAP_FIELD_GOLUBITSKY) {
        if (index == 5)
            (void)fractus_ui_numeric_field_init_int(field, rect, (int32_t)value, FRACTUS_ICON_MIN_ORDER, FRACTUS_ICON_MAX_ORDER);
        else
            (void)fractus_ui_numeric_field_init_float(field, rect, value, -20, 20, 4);
    } else if (fractus_map_has_at_least_four_coefficients(kind)) {
        (void)fractus_ui_numeric_field_init_float(field, rect, value, -5.0, 5.0, 4);
    } else if (kind == FRACTUS_MAP_IKEDA && index == 0) {
        (void)fractus_ui_numeric_field_init_float(field, rect, value, 0.0, 1.0, 4);
    } else {
        (void)fractus_ui_numeric_field_init_float(field, rect, value, -2.0, 2.0, 4);
    }
}

static double *coefficient(fractus_attractor_3d_params *params, int i)
{
    double *values[] = {&params->sigma, &params->rho, &params->beta, &params->d, &params->e, &params->f};
    return values[i];
}

static void init_coefficient(fractus_app_flow_fields *fields, int i, double value)
{
    if (fields->kind == FRACTUS_FLOW_DUFFING) {
        fractus_rect_i32 r = i == 4 ? (fractus_rect_i32){attractor_x0 + 264, attractor_y0 + 100, 60, 20} :
            (fractus_rect_i32){attractor_x0 + 175 + 136 * (i % 2), attractor_y0 + 48 + 26 * (i / 2), 36, 20};
        (void)fractus_ui_numeric_field_init_float(&fields->coefficients[i], r, value,
            i == 4 ? 0 : duffing_min[i], i == 4 ? 360 : duffing_max[i], 2);
        return;
    }
    fractus_rect_i32 rect = {attractor_x0 + 149 + 137 * (i / 3), attractor_y0 + 48 + 26 * (i % 3), 54, 20};
    (void)fractus_ui_numeric_field_init_float(&fields->coefficients[i], rect, value, -10, 10, 2);
}

fractus_status fractus_app_run_attractors_menu_view(
    fractus_attractor_3d_params *dadras_params,
    fractus_attractor_3d_params *chen_params,
    fractus_attractor_3d_params *rossler_params,
    fractus_attractor_3d_params *aizawa_params,
    fractus_attractor_3d_params *duffing_3d_params,
    fractus_attractor_3d_params *chua_params,
    fractus_attractor_3d_params *sprott_f_params,
    fractus_attractor_3d_params *halvorsen_params,
    fractus_attractor_3d_params *thomas_params,
    fractus_attractor_2d_params *ikeda_params,
    fractus_attractor_2d_params *gumowski_params,
    fractus_attractor_2d_params *dejong_params,
    fractus_attractor_2d_params *lozi_params,
    fractus_attractor_2d_params *duffing_params,
    fractus_attractor_2d_params *field_golubitsky_params,
    fractus_attractor_2d_params *svensson_params,
    fractus_attractor_2d_params *pickover_params,
    fractus_attractor_2d_params *tinkerbell_params,
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_attractor_3d_params *flow_params,
    fractus_attractor_3d_params *flow_pending,
    fractus_attractor_2d_params *henon_params,
    fractus_app_attractor_fields *attractor_fields,
    fractus_app_attractor_method *selected_method,
    fractus_app_view *view)
{
    fractus_ui_menu_option options[FRACTUS_APP_ATTRACTOR_METHOD_COUNT + 2];
    int selected_menu = -1;
    int cancelled = 0;
    size_t i;

    const int32_t x0 = attractor_x0;
    const int32_t y0 = attractor_y0;

    if (framebuffer == NULL || fonts == NULL || ui == NULL ||
        tinkerbell_params == NULL || lozi_params == NULL || duffing_params == NULL || field_golubitsky_params == NULL || svensson_params == NULL || pickover_params == NULL || dejong_params == NULL || duffing_3d_params == NULL || chua_params == NULL || sprott_f_params == NULL || halvorsen_params == NULL || thomas_params == NULL || aizawa_params == NULL || gumowski_params == NULL || ikeda_params == NULL || dadras_params == NULL || chen_params == NULL || rossler_params == NULL || flow_params == NULL || flow_pending == NULL || henon_params == NULL || attractor_fields == NULL || selected_method == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    const attractor_dialog *dialog = *view == FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU ? &dialog_3d : &dialog_2d;
    const size_t method_count = dialog->count;
    for (i = 0u; i < method_count; ++i) {
        options[i].bounds = method_bounds(i);
    }
    options[method_count].bounds = (fractus_rect_i32)FRACTUS_APP_RECT(x0 + 194, y0 + 340, x0 + 294, y0 + 360);     /* Dibujar (disabled) */
    options[method_count + 1u].bounds = (fractus_rect_i32)FRACTUS_APP_RECT(x0 + 314, y0 + 340, x0 + 414, y0 + 360); /* Cancelar */

    if (fractus_app_render_attractors_menu(
            framebuffer,
            fonts,
            dialog,
            fractus_ui_active_menu_index(ui, options, method_count + 2u)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_ui_menu(ui, options, method_count + 2u, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == (int)(method_count + 1u)) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
            return FRACTUS_STATUS_OK;
        }
        if (selected_menu < 0 || (size_t)selected_menu >= method_count) return FRACTUS_STATUS_OK;
        selected_menu = dialog->methods[selected_menu];
        if (dialog == &dialog_2d) {
            int ikeda = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_IKEDA;
            *selected_method = (fractus_app_attractor_method)selected_menu;
            if (ikeda && ikeda_params->kind != FRACTUS_MAP_IKEDA) {
                *ikeda_params = (fractus_attractor_2d_params){
                    0.9, 0.4, 0, 0, 1000, 1000000, 1, 255, {0}, FRACTUS_MAP_IKEDA, 0, 0, 0, 0, 0, 0, 0};
            }
            int gm = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA;
            if (gm && gumowski_params->kind != FRACTUS_MAP_GUMOWSKI_MIRA) {
                *gumowski_params = (fractus_attractor_2d_params){
                    0.008, 0.05, 1, 1, 2000, 1000000, 1, 255, {0}, FRACTUS_MAP_GUMOWSKI_MIRA, -0.496, 0, 0, 0, 0, 0, 0};
            }
            int dj = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_PETER_DE_JONG;
            if (dj && dejong_params->kind != FRACTUS_MAP_PETER_DE_JONG) {
                *dejong_params = (fractus_attractor_2d_params){
                    .a = 1.4, .b = -2.3, .c = 2.4, .d = -2.1, .iterations = 1000000,
                    .palette_offset = 1, .palette_span = 255, .kind = FRACTUS_MAP_PETER_DE_JONG};
            }
            int lozi = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_LOZI;
            if (lozi && lozi_params->kind != FRACTUS_MAP_LOZI) {
                *lozi_params = (fractus_attractor_2d_params){
                    .a = 1.7, .b = 0.5, .burn_in = 1000, .iterations = 1000000,
                    .palette_offset = 1, .palette_span = 255, .kind = FRACTUS_MAP_LOZI};
            }
            int duffing = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_DUFFING;
            if (duffing && duffing_params->kind != FRACTUS_MAP_DUFFING) {
                *duffing_params = (fractus_attractor_2d_params){
                    .a = 0.2, .b = 0.3, .c = 1, .d = 1, .burn_in = 500, .iterations = 100000,
                    .palette_offset = 1, .palette_span = 255, .kind = FRACTUS_MAP_DUFFING};
            }
            int icon = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY;
            if (icon && field_golubitsky_params->kind != FRACTUS_MAP_FIELD_GOLUBITSKY) {
                *field_golubitsky_params = (fractus_attractor_2d_params){
                    .a = -2.195, .b = 10, .c = -12, .d = 1, .omega = 0, .symmetry = 3,
                    .x0 = 0.01, .y0 = 0.01, .burn_in = 1000, .iterations = 1000000,
                    .palette_offset = 1, .palette_span = 255, .kind = FRACTUS_MAP_FIELD_GOLUBITSKY};
            }
            int svensson = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_SVENSSON;
            if (svensson && svensson_params->kind != FRACTUS_MAP_SVENSSON) {
                *svensson_params = (fractus_attractor_2d_params){
                    .a = 1.4, .b = 1.56, .c = 1.4, .d = -1.6, .iterations = 1000000,
                    .palette_offset = 1, .palette_span = 255, .kind = FRACTUS_MAP_SVENSSON};
            }
            int pickover = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_PICKOVER;
            if (pickover && pickover_params->kind != FRACTUS_MAP_PICKOVER) {
                *pickover_params = (fractus_attractor_2d_params){
                    .a = -1.7, .b = 1.8, .c = -1.9, .d = -0.4, .iterations = 1000000,
                    .palette_offset = 1, .palette_span = 255, .kind = FRACTUS_MAP_PICKOVER};
            }
            int tinkerbell = selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_TINKERBELL;
            if (tinkerbell && tinkerbell_params->kind != FRACTUS_MAP_TINKERBELL) {
                *tinkerbell_params = (fractus_attractor_2d_params){
                    .a = 0.9, .b = -0.6013, .c = 2.0, .d = 0.5,
                    .x0 = -0.72, .y0 = -0.64, .burn_in = 1000, .iterations = 1000000,
                    .palette_offset = 1, .palette_span = 255, .kind = FRACTUS_MAP_TINKERBELL};
            }
            const fractus_attractor_2d_params *map = tinkerbell ? tinkerbell_params :
                icon ? field_golubitsky_params : duffing ? duffing_params : svensson ? svensson_params : pickover ? pickover_params : dj ? dejong_params :
                gm ? gumowski_params : ikeda ? ikeda_params : lozi ? lozi_params : henon_params;
            int last = map_exponent_row(map->kind);
            double values[] = {map->a, map->b, gm ? map->mu : map->c, map->d, map->omega, map->symmetry, 0};
            values[last] = map_exponent(map->iterations);
            for (int i = 0; i <= last; ++i)
                init_map_field(&attractor_fields->map[i], i, values[i], map->kind);
            if (duffing) {
                attractor_fields->duffing_continuous = map->continuous;
                init_map_field(&attractor_fields->map[5], 5, map->phase_deg, map->kind);
            }
            fractus_attractor_window window = map->window;
            if (ikeda && !window.enabled) window = (fractus_attractor_window){1, -1, 2, -2, 1.5};
            if (tinkerbell && !window.enabled) window = (fractus_attractor_window){1, -2, 1.2, -1.7, 0.7};
            if (lozi && !window.enabled) window = (fractus_attractor_window){1, -1.5, 1.5, -0.75, 0.75};
            if (duffing && !window.enabled) window = (fractus_attractor_window){1, -1.6, 1.6, -1, 1};
            if (icon && !window.enabled) window = (fractus_attractor_window){1, -1, 1, -1, 1};
            if (svensson && !window.enabled) window = (fractus_attractor_window){1, -3, 3, -3, 3};
            if (pickover && !window.enabled) window = (fractus_attractor_window){1, -3, 3, -2, 2};
            if (dj && !window.enabled) window = (fractus_attractor_window){1, -2, 2, -2, 2};
            if (gm && !window.enabled) window = (fractus_attractor_window){1, -18, 22, -20, 12};
            fractus_attractor_panel_init(&attractor_fields->panel, window, gm, FRACTUS_FLOW_PROJECTION_XY);
            attractor_fields->panel.manual = map->window.enabled;
            attractor_fields->map_error = 0;
            *view = FRACTUS_APP_VIEW_ATTRACTORS_CONFIG;
        } else {
            *selected_method = (fractus_app_attractor_method)selected_menu;
            if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_DUFFING_3D) {
                if (duffing_3d_params->kind != FRACTUS_FLOW_DUFFING) {
                    *duffing_3d_params = (fractus_attractor_3d_params){
                        .sigma = 0.2, .rho = 0.3, .beta = 1, .d = 1, .dt = 0.025, .iterations = 10000u,
                        .projection = FRACTUS_FLOW_PROJECTION_CUSTOM, .rot_x = 30, .rot_y = -20,
                        .palette_offset = FRACTUS_PALETTE_OFFSET, .palette_span = FRACTUS_PALETTE_SPAN,
                        .kind = FRACTUS_FLOW_DUFFING};
                }
                flow_params = duffing_3d_params;
            } else if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_CHUA) {
                if (chua_params->kind != FRACTUS_FLOW_CHUA) {
                    *chua_params = (fractus_attractor_3d_params){
                        .sigma = 15.6, .rho = 28, .dt = 0.01, .iterations = 50000u,
                        .projection = FRACTUS_FLOW_PROJECTION_CUSTOM, .rot_x = 68,
                        .palette_offset = FRACTUS_PALETTE_OFFSET, .palette_span = FRACTUS_PALETTE_SPAN,
                        .kind = FRACTUS_FLOW_CHUA};
                }
                flow_params = chua_params;
            } else if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F) {
                if (sprott_f_params->kind != FRACTUS_FLOW_SPROTT_F) {
                    *sprott_f_params = (fractus_attractor_3d_params){
                        .sigma = 0.5, .dt = 0.02, .iterations = 12000u,
                        .projection = FRACTUS_FLOW_PROJECTION_CUSTOM, .rot_y = 45, .rot_z = 90,
                        .palette_offset = FRACTUS_PALETTE_OFFSET, .palette_span = FRACTUS_PALETTE_SPAN,
                        .kind = FRACTUS_FLOW_SPROTT_F};
                }
                flow_params = sprott_f_params;
            } else if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_HALVORSEN) {
                if (halvorsen_params->kind != FRACTUS_FLOW_HALVORSEN) {
                    *halvorsen_params = (fractus_attractor_3d_params){
                        .sigma = 1.4, .dt = 0.01, .iterations = 50000u,
                        .projection = FRACTUS_FLOW_PROJECTION_CUSTOM, .rot_x = -35.3, .rot_y = 45,
                        .palette_offset = FRACTUS_PALETTE_OFFSET, .palette_span = FRACTUS_PALETTE_SPAN,
                        .kind = FRACTUS_FLOW_HALVORSEN};
                }
                flow_params = halvorsen_params;
            } else if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_THOMAS) {
                if (thomas_params->kind != FRACTUS_FLOW_THOMAS) {
                    *thomas_params = (fractus_attractor_3d_params){
                        0, 0.208186, 0, 0.05, 50000u, FRACTUS_FLOW_PROJECTION_CUSTOM,
                        -35.3, 45, 0, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, {0},
                        FRACTUS_FLOW_THOMAS, 0, 0, 0};
                }
                flow_params = thomas_params;
            } else if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_AIZAWA) {
                if (aizawa_params->kind != FRACTUS_FLOW_AIZAWA) {
                    *aizawa_params = (fractus_attractor_3d_params){
                        0.95, 0.70, 0.60, 0.01, 50000u, FRACTUS_FLOW_PROJECTION_CUSTOM,
                        20, -25, 0, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, {0},
                        FRACTUS_FLOW_AIZAWA, 3.5, 0.25, 0.10};
                }
                flow_params = aizawa_params;
            } else if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_DADRAS) {
                if (dadras_params->kind != FRACTUS_FLOW_DADRAS) {
                    *dadras_params = (fractus_attractor_3d_params){
                        3, 2.7, 1.7, 0.005, 30000u, FRACTUS_FLOW_PROJECTION_XZ,
                        0, 0, 0, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, {0}, FRACTUS_FLOW_DADRAS, 2, 9, 0};
                }
                flow_params = dadras_params;
            } else if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_CHEN) {
                if (chen_params->kind != FRACTUS_FLOW_CHEN) {
                    *chen_params = (fractus_attractor_3d_params){
                        35, 3, 28, 0.005, 30000u, FRACTUS_FLOW_PROJECTION_XZ,
                        0, 0, 0, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, {0}, FRACTUS_FLOW_CHEN, 0, 0, 0};
                }
                flow_params = chen_params;
            } else if (selected_menu == FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER) {
                if (rossler_params->kind != FRACTUS_FLOW_ROSSLER) {
                    *rossler_params = (fractus_attractor_3d_params){
                        0.2, 0.2, 5.7, 0.01, 50000u, FRACTUS_FLOW_PROJECTION_CUSTOM,
                        55, -20, 0, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, {0}, FRACTUS_FLOW_ROSSLER, 0, 0, 0};
                }
                flow_params = rossler_params;
            }
            *flow_pending = *flow_params;
            attractor_fields->flow.kind = flow_params->kind;
            int aizawa = flow_params->kind == FRACTUS_FLOW_AIZAWA;
            fractus_attractor_window window = flow_params->window;
            if (flow_params->kind == FRACTUS_FLOW_CHUA && !window.enabled)
                window = (fractus_attractor_window){1, -3, 3, -3, 3};
            if (flow_params->kind == FRACTUS_FLOW_SPROTT_F && !window.enabled)
                window = (fractus_attractor_window){1, -6, 6, -6, 6};
            if (flow_params->kind == FRACTUS_FLOW_HALVORSEN && !window.enabled)
                window = (fractus_attractor_window){1, -16, 16, -16, 16};
            if (flow_params->kind == FRACTUS_FLOW_THOMAS && !window.enabled)
                window = (fractus_attractor_window){1, -6, 6, -6, 6};
            int duffing3d = flow_params->kind == FRACTUS_FLOW_DUFFING;
            if (aizawa || duffing3d || flow_params->kind == FRACTUS_FLOW_DADRAS) {
                double limit = aizawa ? 2 : duffing3d ? 5 : 20;
                if (!window.enabled) window = (fractus_attractor_window){1, -limit, limit, -limit, limit};
                for (int i = 0; i < (aizawa ? 6 : 5); ++i)
                    init_coefficient(&attractor_fields->flow, i, *coefficient(flow_pending, i));
            }
            fractus_attractor_panel_init(&attractor_fields->panel, window, !duffing3d && !aizawa && flow_params->kind != FRACTUS_FLOW_CHUA, flow_params->projection);
            attractor_fields->panel.manual = flow_params->window.enabled;
            fractus_app_init_flow_fields(
                &attractor_fields->flow,
                flow_pending->sigma,
                flow_pending->rho,
                flow_pending->beta,
                flow_pending->dt,
                flow_pending->iterations,
                flow_pending->rot_x,
                flow_pending->rot_y,
                flow_pending->rot_z);
            *view = FRACTUS_APP_VIEW_ATTRACTORS_CONFIG;
        }
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_app_run_flow_config_view(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_attractor_3d_params *params,
    fractus_attractor_3d_params *pending,
    fractus_app_flow_fields *fields,
    fractus_attractor_panel *panel,
    fractus_app_view *view)
{
    const int32_t x0 = attractor_x0;
    const int32_t y0 = attractor_y0;
    const fractus_ui_radio_option proj_options[] = {
        {FRACTUS_APP_RECT(x0 + 224, y0 + 178, x0 + 264, y0 + 198), "X-Z"},
        {FRACTUS_APP_RECT(x0 + 267, y0 + 178, x0 + 307, y0 + 198), "X-Y"},
        {FRACTUS_APP_RECT(x0 + 310, y0 + 178, x0 + 350, y0 + 198), "Y-Z"},
        {FRACTUS_APP_RECT(x0 + 354, y0 + 178, x0 + 394, y0 + 198), "3D"}
    };
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY + FRACTUS_VIEW_CONTROLS];
    fractus_rect_i32 box_3d = {x0 + 133, y0 + 208, 90, 86};
    size_t dialog_entry_count;
    int selected_menu = -1;
    int cancelled = 0;
    int skip_mouse_input = 0;
    int active_index;
    int is_3d_active;

    if (framebuffer == NULL || fonts == NULL || ui == NULL ||
        params == NULL || pending == NULL || fields == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    dialog_entry_count = fractus_app_build_flow_config_entries(dialog_entries, FRACTUS_APP_ARRAY_COUNT(dialog_entries));
    int aizawa = pending->kind == FRACTUS_FLOW_AIZAWA;
    int sprott_f = pending->kind == FRACTUS_FLOW_SPROTT_F;
    int halvorsen = pending->kind == FRACTUS_FLOW_HALVORSEN;
    int chua = pending->kind == FRACTUS_FLOW_CHUA;
    int duffing3d = pending->kind == FRACTUS_FLOW_DUFFING;
    int dadras = pending->kind == FRACTUS_FLOW_DADRAS;
    int grid_count = duffing3d || dadras ? 5 : aizawa ? 6 : 0;
    int extra_buttons = grid_count ? 2 * (grid_count - 3) : 0;
    fractus_app_attractor_method method = duffing3d ? FRACTUS_APP_ATTRACTOR_METHOD_DUFFING_3D :
        chua ? FRACTUS_APP_ATTRACTOR_METHOD_CHUA :
        sprott_f ? FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F :
        halvorsen ? FRACTUS_APP_ATTRACTOR_METHOD_HALVORSEN :
        pending->kind == FRACTUS_FLOW_THOMAS ? FRACTUS_APP_ATTRACTOR_METHOD_THOMAS :
        dadras ? FRACTUS_APP_ATTRACTOR_METHOD_DADRAS :
        aizawa ? FRACTUS_APP_ATTRACTOR_METHOD_AIZAWA :
        pending->kind == FRACTUS_FLOW_CHEN ? FRACTUS_APP_ATTRACTOR_METHOD_CHEN :
        pending->kind == FRACTUS_FLOW_ROSSLER ? FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER : FRACTUS_APP_ATTRACTOR_METHOD_LORENZ;
    const int extra = (int)dialog_entry_count;
    int thomas = pending->kind == FRACTUS_FLOW_THOMAS;
    int single_coefficient = thomas || halvorsen || sprott_f;
    int first_button = single_coefficient ? FRACTUS_APP_FLOW_BETA_DEC :
        chua ? FRACTUS_APP_FLOW_RHO_DEC : 0;
    if (first_button) {
        for (int i = 0; i < first_button; ++i)
            dialog_entries[i].bounds = (fractus_rect_i32){0};
        for (int i = first_button; i < 10; ++i)
            dialog_entries[i].bounds.y -= 26 * (first_button / 2);
    }
    if (grid_count) {
        for (int i = 0; i < grid_count; ++i) {
            fractus_rect_i32 r = fields->coefficients[i].bounds;
            int n = i < 3 ? 2 * i : extra + 2 * (i - 3);
            int width = duffing3d ? (i == 4 ? 30 : 18) : 22;
            int left = r.x + r.width + 5;
            fractus_app_set_button(&dialog_entries[n], left, r.y, left + width, r.y + 20, 8, 0, "-");
            left += width + 5;
            fractus_app_set_button(&dialog_entries[n+1], left, r.y, left + width, r.y + 20, 8, 0, "+");
        }
        dialog_entry_count += extra_buttons;
    }
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    size_t option_count = dialog_entry_count + fractus_attractor_panel_options(panel, dialog_options + dialog_entry_count);
    active_index = fractus_ui_active_menu_index(ui, dialog_options, option_count);
    is_3d_active = (pending->projection == FRACTUS_FLOW_PROJECTION_CUSTOM);

    /* 1. Base y panel derecho */
    if (fractus_app_render_attractors_base(framebuffer, fonts, &dialog_3d, method, -1) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 2. Textos, campos numericos y radio buttons */
    if (grid_count) {
        for (int i = 0; i < grid_count; ++i) {
            fractus_ui_numeric_field *field = &fields->coefficients[i];
            char label[] = {(char)('a' + i), 0};
            static const char *const duffing_labels[] = {"Amort.", "Amplitud", "Frec. ang.", "Lineal", "Fase inicial (0-360)"};
            int left = duffing3d ? x0 + 133 + 136 * (i % 2) : field->bounds.x - 16;
            if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL,
                    left, field->bounds.y + 5, 0u, duffing3d ? duffing_labels[i] : label) != FRACTUS_STATUS_OK ||
                fractus_ui_draw_numeric_field(framebuffer, fonts, field) != FRACTUS_STATUS_OK)
                return FRACTUS_STATUS_ERROR;
        }
        if (fractus_ui_draw_button_list(framebuffer, fonts, dialog_entries + extra, extra_buttons,
                active_index >= extra && active_index < extra + extra_buttons ? active_index - extra : -1) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
    } else if (chua) {
        if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL,
                x0 + 133, y0 + 53, 0u, "Alfa (14-16)") != FRACTUS_STATUS_OK ||
            fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->sigma) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL,
                x0 + 133, y0 + 79, 0u, "Beta (27-32)") != FRACTUS_STATUS_OK ||
            fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->rho) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
    } else if (single_coefficient) {
        if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL,
                x0 + 133, y0 + 53, 0u, sprott_f ? "a (0.10-0.51)" : halvorsen ? "a (1.30-2.00)" : "b (0.001-1.000)") != FRACTUS_STATUS_OK ||
            fractus_ui_draw_numeric_field(framebuffer, fonts, thomas ? &fields->rho : &fields->sigma) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
    } else if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 133, y0 + 53, 0u, pending->kind == FRACTUS_FLOW_CHEN ? "a (0.10-50.00)" : pending->kind == FRACTUS_FLOW_ROSSLER ? "a (0.01-1.00)" : "Sigma (0.10-50.00)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->sigma) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 133, y0 + 79, 0u, pending->kind == FRACTUS_FLOW_CHEN ? "b (0.10-100.00)" : pending->kind == FRACTUS_FLOW_ROSSLER ? "b (0.01-1.00)" : "Rho (0.10-100.00)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->rho) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 133, y0 + 105, 0u, pending->kind == FRACTUS_FLOW_CHEN ? "c (0.10-50.00)" : pending->kind == FRACTUS_FLOW_ROSSLER ? "c (0.10-20.00)" : "Beta (0.10-20.00)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->beta) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
    if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 133, fields->dt.bounds.y + 5, 0u, "Paso dt (0.001-0.100)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->dt) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 133, fields->iterations.bounds.y + 5, 0u, "Iteraciones (1000-99999)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->iterations) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 133, y0 + 183, 0u, "Proyección") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(
            framebuffer,
            fonts,
            proj_options,
            FRACTUS_APP_ARRAY_COUNT(proj_options),
            (int)pending->projection,
            (active_index >= FRACTUS_APP_FLOW_PROJ_XZ && active_index <= FRACTUS_APP_FLOW_PROJ_3D) ?
                active_index - FRACTUS_APP_FLOW_PROJ_XZ : -1) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Selector de perspectiva 3D interactivo */
    fractus_app_draw_3d_axes(framebuffer, fonts, box_3d, pending->rot_x, pending->rot_y, pending->rot_z, is_3d_active);

    /* 4. Campos numericos de rotacion */
    if (fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 240, y0 + 213, 0u, "Ángulo X") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->rot_x) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 240, y0 + 239, 0u, "Ángulo Y") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->rot_y) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 240, y0 + 265, 0u, "Ángulo Z") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_numeric_field(framebuffer, fonts, &fields->rot_z) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 309, y0 + 290, 7u, dadras ? "Punto inicial: (5, 0, -4)" : duffing3d ? "Posición y velocidad iniciales: 0" : "Punto inicial: (0.1, 0.0, 0.0)") != FRACTUS_STATUS_OK ||
        ((aizawa || dadras) && fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL,
            x0 + 309, y0 + 302, 7u, dadras ? "a-e (-10-10)" : "a-f (-10-10)") != FRACTUS_STATUS_OK) ||
        fractus_ui_draw_button_list(
            framebuffer,
            fonts,
            dialog_entries + first_button,
            10u - first_button,
            (active_index >= first_button && active_index < 10) ? active_index - first_button : -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(
            framebuffer,
            fonts,
            &dialog_entries[FRACTUS_APP_FLOW_DRAW],
            2u,
            (active_index >= FRACTUS_APP_FLOW_DRAW) ? active_index - FRACTUS_APP_FLOW_DRAW : -1) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    int panel_editing;
    if (fractus_attractor_panel_draw(panel, framebuffer, fonts, ui, active_index - (int)dialog_entry_count,
            pending->projection, &panel_editing) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
    if (panel_editing) return FRACTUS_STATUS_OK;

    if (grid_count) {
        for (int i = 0; i < grid_count; ++i) {
            fractus_ui_numeric_field *field = &fields->coefficients[i];
            if (ui->release_pending && ui->release_event.buttons.left) {
                if (field->editing) {
                    double value;
                    if (fractus_ui_numeric_field_get_float(field, &value) == FRACTUS_STATUS_OK)
                        *coefficient(pending, i) = value;
                    init_coefficient(fields, i, *coefficient(pending, i));
                }
                if (fractus_ui_point_in_rect(ui->release_event.position, field->bounds))
                    (void)fractus_ui_numeric_field_begin_edit(field);
            } else if (field->editing) {
                int accepted = 0, discarded = 0;
                double value;
                (void)fractus_ui_numeric_field_handle_input(field, ui, fonts, &accepted, &discarded);
                if (accepted && fractus_ui_numeric_field_get_float(field, &value) == FRACTUS_STATUS_OK)
                    *coefficient(pending, i) = value;
                if (accepted || discarded) init_coefficient(fields, i, *coefficient(pending, i));
                return FRACTUS_STATUS_OK;
            }
        }
    }

    /* 5. Interaccion con el selector 3D (arrastre con raton) */
    if (ui->press_pending && fractus_ui_point_in_rect(ui->press_event.position, box_3d)) {
        fields->is_dragging_3d = (ui->press_event.buttons.right) ? 2 : 1;
        fields->drag_start_pos = ui->press_event.position;
        fields->drag_start_rot_x = pending->rot_x;
        fields->drag_start_rot_y = pending->rot_y;
        fields->drag_start_rot_z = pending->rot_z;
        pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
    }

    if (fields->is_dragging_3d != 0) {
        if (!ui->buttons_down.left && !ui->buttons_down.right) {
            fields->is_dragging_3d = 0;
        } else {
            int32_t dx = ui->pointer_position.x - fields->drag_start_pos.x;
            int32_t dy = ui->pointer_position.y - fields->drag_start_pos.y;

            if (fields->is_dragging_3d == 1) {
                double nx = fields->drag_start_rot_x - (double)dy * 1.5;
                double ny = fields->drag_start_rot_y + (double)dx * 1.5;
                while (nx > 180.0) nx -= 360.0;
                while (nx < -180.0) nx += 360.0;
                while (ny > 180.0) ny -= 360.0;
                while (ny < -180.0) ny += 360.0;
                pending->rot_x = nx;
                pending->rot_y = ny;
            } else if (fields->is_dragging_3d == 2) {
                double nz = fields->drag_start_rot_z + (double)dx * 1.5;
                while (nz > 180.0) nz -= 360.0;
                while (nz < -180.0) nz += 360.0;
                pending->rot_z = nz;
            }

            pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            fractus_app_init_flow_fields(
                fields,
                pending->sigma,
                pending->rho,
                pending->beta,
                pending->dt,
                pending->iterations,
                pending->rot_x,
                pending->rot_y,
                pending->rot_z);
            skip_mouse_input = 1;
        }
    }

    /* 6. Gestion de foco y edicion de campos */
    if (ui->release_pending && ui->release_event.buttons.left && !fields->is_dragging_3d) {
        fractus_point_i32 click_pos = ui->release_event.position;
        fractus_ui_numeric_field *clicked_field = NULL;

        /* Otro clic en el atractor activo vuelve al selector 3D */
        if (fractus_ui_point_in_rect(click_pos, selected_bounds(&dialog_3d, method))) {
            *view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
            return FRACTUS_STATUS_OK;
        }

        if (!grid_count && fractus_ui_point_in_rect(click_pos, fields->sigma.bounds)) {
            clicked_field = &fields->sigma;
        } else if (!grid_count && fractus_ui_point_in_rect(click_pos, fields->rho.bounds)) {
            clicked_field = &fields->rho;
        } else if (!grid_count && fractus_ui_point_in_rect(click_pos, fields->beta.bounds)) {
            clicked_field = &fields->beta;
        } else if (fractus_ui_point_in_rect(click_pos, fields->dt.bounds)) {
            clicked_field = &fields->dt;
        } else if (fractus_ui_point_in_rect(click_pos, fields->iterations.bounds)) {
            clicked_field = &fields->iterations;
        } else if (fractus_ui_point_in_rect(click_pos, fields->rot_x.bounds)) {
            clicked_field = &fields->rot_x;
        } else if (fractus_ui_point_in_rect(click_pos, fields->rot_y.bounds)) {
            clicked_field = &fields->rot_y;
        } else if (fractus_ui_point_in_rect(click_pos, fields->rot_z.bounds)) {
            clicked_field = &fields->rot_z;
        }

        if (clicked_field != NULL) {
            double fval;
            int32_t ival;
            if (fields->sigma.editing && fractus_ui_numeric_field_get_float(&fields->sigma, &fval) == FRACTUS_STATUS_OK) {
                pending->sigma = fval;
            }
            if (fields->rho.editing && fractus_ui_numeric_field_get_float(&fields->rho, &fval) == FRACTUS_STATUS_OK) {
                pending->rho = fval;
            }
            if (fields->beta.editing && fractus_ui_numeric_field_get_float(&fields->beta, &fval) == FRACTUS_STATUS_OK) {
                pending->beta = fval;
            }
            if (fields->dt.editing && fractus_ui_numeric_field_get_float(&fields->dt, &fval) == FRACTUS_STATUS_OK) {
                pending->dt = fval;
            }
            if (fields->iterations.editing && fractus_ui_numeric_field_get_int(&fields->iterations, &ival) == FRACTUS_STATUS_OK) {
                pending->iterations = (uint32_t)ival;
            }
            if (fields->rot_x.editing && fractus_ui_numeric_field_get_float(&fields->rot_x, &fval) == FRACTUS_STATUS_OK) {
                pending->rot_x = fval;
                pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            }
            if (fields->rot_y.editing && fractus_ui_numeric_field_get_float(&fields->rot_y, &fval) == FRACTUS_STATUS_OK) {
                pending->rot_y = fval;
                pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            }
            if (fields->rot_z.editing && fractus_ui_numeric_field_get_float(&fields->rot_z, &fval) == FRACTUS_STATUS_OK) {
                pending->rot_z = fval;
                pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            }

            fractus_app_init_flow_fields(
                fields,
                pending->sigma,
                pending->rho,
                pending->beta,
                pending->dt,
                pending->iterations,
                pending->rot_x,
                pending->rot_y,
                pending->rot_z);

            if (clicked_field == &fields->sigma) {
                (void)fractus_ui_numeric_field_begin_edit(&fields->sigma);
            } else if (clicked_field == &fields->rho) {
                (void)fractus_ui_numeric_field_begin_edit(&fields->rho);
            } else if (clicked_field == &fields->beta) {
                (void)fractus_ui_numeric_field_begin_edit(&fields->beta);
            } else if (clicked_field == &fields->dt) {
                (void)fractus_ui_numeric_field_begin_edit(&fields->dt);
            } else if (clicked_field == &fields->iterations) {
                (void)fractus_ui_numeric_field_begin_edit(&fields->iterations);
            } else if (clicked_field == &fields->rot_x) {
                (void)fractus_ui_numeric_field_begin_edit(&fields->rot_x);
            } else if (clicked_field == &fields->rot_y) {
                (void)fractus_ui_numeric_field_begin_edit(&fields->rot_y);
            } else if (clicked_field == &fields->rot_z) {
                (void)fractus_ui_numeric_field_begin_edit(&fields->rot_z);
            }
        } else {
            double fval;
            int32_t ival;
            if (fields->sigma.editing && fractus_ui_numeric_field_get_float(&fields->sigma, &fval) == FRACTUS_STATUS_OK) {
                pending->sigma = fval;
            }
            if (fields->rho.editing && fractus_ui_numeric_field_get_float(&fields->rho, &fval) == FRACTUS_STATUS_OK) {
                pending->rho = fval;
            }
            if (fields->beta.editing && fractus_ui_numeric_field_get_float(&fields->beta, &fval) == FRACTUS_STATUS_OK) {
                pending->beta = fval;
            }
            if (fields->dt.editing && fractus_ui_numeric_field_get_float(&fields->dt, &fval) == FRACTUS_STATUS_OK) {
                pending->dt = fval;
            }
            if (fields->iterations.editing && fractus_ui_numeric_field_get_int(&fields->iterations, &ival) == FRACTUS_STATUS_OK) {
                pending->iterations = (uint32_t)ival;
            }
            if (fields->rot_x.editing && fractus_ui_numeric_field_get_float(&fields->rot_x, &fval) == FRACTUS_STATUS_OK) {
                pending->rot_x = fval;
                pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            }
            if (fields->rot_y.editing && fractus_ui_numeric_field_get_float(&fields->rot_y, &fval) == FRACTUS_STATUS_OK) {
                pending->rot_y = fval;
                pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            }
            if (fields->rot_z.editing && fractus_ui_numeric_field_get_float(&fields->rot_z, &fval) == FRACTUS_STATUS_OK) {
                pending->rot_z = fval;
                pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            }
            fractus_app_init_flow_fields(
                fields,
                pending->sigma,
                pending->rho,
                pending->beta,
                pending->dt,
                pending->iterations,
                pending->rot_x,
                pending->rot_y,
                pending->rot_z);
        }
    }

    /* 7. Edicion activa por teclado */
    {
        int edit_accepted = 0;
        int edit_cancelled = 0;
        fractus_ui_numeric_field *active_field = NULL;

        if (fields->sigma.editing) active_field = &fields->sigma;
        else if (fields->rho.editing) active_field = &fields->rho;
        else if (fields->beta.editing) active_field = &fields->beta;
        else if (fields->dt.editing) active_field = &fields->dt;
        else if (fields->iterations.editing) active_field = &fields->iterations;
        else if (fields->rot_x.editing) active_field = &fields->rot_x;
        else if (fields->rot_y.editing) active_field = &fields->rot_y;
        else if (fields->rot_z.editing) active_field = &fields->rot_z;

        if (active_field != NULL) {
            if (fractus_ui_numeric_field_handle_input(active_field, ui, fonts, &edit_accepted, &edit_cancelled) == FRACTUS_STATUS_OK) {
                if (edit_accepted) {
                    double fval;
                    int32_t ival;
                    if (active_field == &fields->sigma && fractus_ui_numeric_field_get_float(active_field, &fval) == FRACTUS_STATUS_OK) {
                        pending->sigma = fval;
                    } else if (active_field == &fields->rho && fractus_ui_numeric_field_get_float(active_field, &fval) == FRACTUS_STATUS_OK) {
                        pending->rho = fval;
                    } else if (active_field == &fields->beta && fractus_ui_numeric_field_get_float(active_field, &fval) == FRACTUS_STATUS_OK) {
                        pending->beta = fval;
                    } else if (active_field == &fields->dt && fractus_ui_numeric_field_get_float(active_field, &fval) == FRACTUS_STATUS_OK) {
                        pending->dt = fval;
                    } else if (active_field == &fields->iterations && fractus_ui_numeric_field_get_int(active_field, &ival) == FRACTUS_STATUS_OK) {
                        pending->iterations = (uint32_t)ival;
                    } else if (active_field == &fields->rot_x && fractus_ui_numeric_field_get_float(active_field, &fval) == FRACTUS_STATUS_OK) {
                        pending->rot_x = fval;
                        pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
                    } else if (active_field == &fields->rot_y && fractus_ui_numeric_field_get_float(active_field, &fval) == FRACTUS_STATUS_OK) {
                        pending->rot_y = fval;
                        pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
                    } else if (active_field == &fields->rot_z && fractus_ui_numeric_field_get_float(active_field, &fval) == FRACTUS_STATUS_OK) {
                        pending->rot_z = fval;
                        pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
                    }
                    fractus_app_init_flow_fields(
                        fields,
                        pending->sigma,
                        pending->rho,
                        pending->beta,
                        pending->dt,
                        pending->iterations,
                        pending->rot_x,
                        pending->rot_y,
                        pending->rot_z);
                } else if (edit_cancelled) {
                    fractus_app_init_flow_fields(
                        fields,
                        pending->sigma,
                        pending->rho,
                        pending->beta,
                        pending->dt,
                        pending->iterations,
                        pending->rot_x,
                        pending->rot_y,
                        pending->rot_z);
                }
            }
            skip_mouse_input = 1;
        }
    }

    /* 8. Raton y acciones de botones y radio list */
    if (!skip_mouse_input && fractus_ui_menu(ui, dialog_options, option_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == FRACTUS_APP_FLOW_CANCEL) {
            *view = FRACTUS_APP_VIEW_ATTRACTORS_3D_MENU;
        } else if (selected_menu >= (int)dialog_entry_count) {
            fractus_attractor_panel_action(panel, selected_menu - (int)dialog_entry_count);
        } else if (grid_count && selected_menu >= 0 && (selected_menu < 6 || selected_menu >= extra)) {
            int button = selected_menu < 6 ? selected_menu : selected_menu - extra + 6;
            int index = button / 2;
            double *value = coefficient(pending, index);
            double step = duffing3d && index == 4 ? 1 : 0.01;
            double low = !duffing3d ? -10 : index == 4 ? 0 : duffing_min[index];
            double high = !duffing3d ? 10 : index == 4 ? 360 : duffing_max[index];
            *value = fractus_app_clamp_f64(*value + (button % 2 ? step : -step), low, high);
            init_coefficient(fields, index, *value);
        } else if (selected_menu == FRACTUS_APP_FLOW_DRAW) {
            if (!fractus_attractor_panel_read(panel, &pending->window)) return FRACTUS_STATUS_OK;
            *params = *pending;
            *view = FRACTUS_APP_VIEW_ATTRACTOR_3D;
        } else if (chua && selected_menu >= first_button && selected_menu < FRACTUS_APP_FLOW_DT_DEC) {
            double step = selected_menu % 2 ? 0.1 : -0.1;
            if (selected_menu < first_button + 2)
                pending->sigma = fractus_app_clamp_f64(pending->sigma + step, 14, 16);
            else
                pending->rho = fractus_app_clamp_f64(pending->rho + step, 27, 32);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt,
                pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_SIGMA_DEC) {
            pending->sigma = fractus_app_clamp_f64(pending->sigma - (pending->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 0.5),
                pending->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 0.10, pending->kind == FRACTUS_FLOW_ROSSLER ? 1.0 : 50.00);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_SIGMA_INC) {
            pending->sigma = fractus_app_clamp_f64(pending->sigma + (pending->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 0.5),
                pending->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 0.10, pending->kind == FRACTUS_FLOW_ROSSLER ? 1.0 : 50.00);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_RHO_DEC) {
            pending->rho = fractus_app_clamp_f64(pending->rho - (pending->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 1.0),
                pending->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 0.10, pending->kind == FRACTUS_FLOW_ROSSLER ? 1.0 : 100.00);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_RHO_INC) {
            pending->rho = fractus_app_clamp_f64(pending->rho + (pending->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 1.0),
                pending->kind == FRACTUS_FLOW_ROSSLER ? 0.01 : 0.10, pending->kind == FRACTUS_FLOW_ROSSLER ? 1.0 : 100.00);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (single_coefficient && (selected_menu == FRACTUS_APP_FLOW_BETA_DEC || selected_menu == FRACTUS_APP_FLOW_BETA_INC)) {
            int sign = selected_menu == FRACTUS_APP_FLOW_BETA_INC ? 1 : -1;
            if (halvorsen || sprott_f)
                pending->sigma = fractus_app_clamp_f64(pending->sigma + sign * 0.01,
                    sprott_f ? 0.10 : 1.30, sprott_f ? 0.51 : 2.00);
            else
                pending->rho = fractus_app_clamp_f64(pending->rho + sign * 0.001, 0.001, 1.0);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_BETA_DEC) {
            pending->beta = fractus_app_clamp_f64(pending->beta - 0.1, 0.10, pending->kind == FRACTUS_FLOW_CHEN ? 50.00 : 20.00);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_BETA_INC) {
            pending->beta = fractus_app_clamp_f64(pending->beta + 0.1, 0.10, pending->kind == FRACTUS_FLOW_CHEN ? 50.00 : 20.00);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_DT_DEC) {
            pending->dt = fractus_app_clamp_f64(pending->dt - 0.001, 0.001, 0.100);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_DT_INC) {
            pending->dt = fractus_app_clamp_f64(pending->dt + 0.001, 0.001, 0.100);
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_ITERATIONS_DEC) {
            pending->iterations = (pending->iterations > 1000u) ? (pending->iterations - 1000u) : 1000u;
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_ITERATIONS_INC) {
            pending->iterations = (pending->iterations <= 98999u) ? (pending->iterations + 1000u) : 99999u;
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_PROJ_XZ) {
            pending->projection = FRACTUS_FLOW_PROJECTION_XZ;
            pending->rot_x = 0.0;
            pending->rot_y = 0.0;
            pending->rot_z = 0.0;
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_PROJ_XY) {
            pending->projection = FRACTUS_FLOW_PROJECTION_XY;
            pending->rot_x = 90.0;
            pending->rot_y = 0.0;
            pending->rot_z = 0.0;
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_PROJ_YZ) {
            pending->projection = FRACTUS_FLOW_PROJECTION_YZ;
            pending->rot_x = 0.0;
            pending->rot_y = -90.0;
            pending->rot_z = 0.0;
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        } else if (selected_menu == FRACTUS_APP_FLOW_PROJ_3D) {
            pending->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            if (pending->rot_x == 0.0 && pending->rot_y == 0.0 && pending->rot_z == 0.0) {
                pending->rot_x = 35.0;
                pending->rot_y = 45.0;
                pending->rot_z = 0.0;
            }
            fractus_app_init_flow_fields(fields, pending->sigma, pending->rho, pending->beta, pending->dt, pending->iterations, pending->rot_x, pending->rot_y, pending->rot_z);
        }
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status run_map_config(
    fractus_framebuffer *fb, const fractus_font_library *fonts, fractus_ui_context *ui,
    fractus_attractor_2d_params *params, fractus_app_attractor_fields *fields, fractus_app_view *view)
{
    const int32_t x = attractor_x0, y = attractor_y0;
    int ikeda = params->kind == FRACTUS_MAP_IKEDA;
    int gm = params->kind == FRACTUS_MAP_GUMOWSKI_MIRA;
    int has_cd = fractus_map_has_at_least_four_coefficients(params->kind);
    int tinkerbell = params->kind == FRACTUS_MAP_TINKERBELL;
    fractus_app_attractor_method method = tinkerbell ? FRACTUS_APP_ATTRACTOR_METHOD_TINKERBELL :
        params->kind == FRACTUS_MAP_LOZI ? FRACTUS_APP_ATTRACTOR_METHOD_LOZI :
        params->kind == FRACTUS_MAP_DUFFING ? FRACTUS_APP_ATTRACTOR_METHOD_DUFFING :
        params->kind == FRACTUS_MAP_FIELD_GOLUBITSKY ? FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY :
        params->kind == FRACTUS_MAP_SVENSSON ? FRACTUS_APP_ATTRACTOR_METHOD_SVENSSON :
        params->kind == FRACTUS_MAP_PICKOVER ? FRACTUS_APP_ATTRACTOR_METHOD_PICKOVER :
        params->kind == FRACTUS_MAP_PETER_DE_JONG ? FRACTUS_APP_ATTRACTOR_METHOD_PETER_DE_JONG :
        gm ? FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA :
        ikeda ? FRACTUS_APP_ATTRACTOR_METHOD_IKEDA : FRACTUS_APP_ATTRACTOR_METHOD_HENON;
    int last = map_exponent_row(params->kind);
    int icon = params->kind == FRACTUS_MAP_FIELD_GOLUBITSKY;
    const char *labels[7] = {ikeda ? "u (0-1)" : "a (-2-2)", ikeda ? "Fase (-2-2)" : "b (-2-2)", "mu (-2-2)"};
    int duffing = params->kind == FRACTUS_MAP_DUFFING;
    if (duffing) {
        labels[0] = "Amortiguación (0-1)";
        labels[1] = "Amplitud (0-2)";
        labels[2] = "Frecuencia angular (0.5-2)";
        labels[3] = "Término lineal (-2-2)";
    } else if (icon) {
        labels[0] = "Lambda (-20-20)";
        labels[1] = "Alfa (-20-20)";
        labels[2] = "Beta (-20-20)";
        labels[3] = "Gamma (-20-20)";
        labels[4] = "Omega (-20-20)";
        labels[5] = "Orden de simetría (2-32)";
    } else if (has_cd) {
        labels[0] = "a (-5-5)";
        labels[1] = "b (-5-5)";
        labels[2] = "c (-5-5)";
        labels[3] = "d (-5-5)";
    }
    labels[last] = "Puntos (exponente 2-12)";
    int last_field = last + duffing;
    if (duffing) labels[5] = "Fase inicial (0-360)";
    const fractus_ui_radio_option modes[] = {
        {FRACTUS_APP_RECT(x + 133, y + 230, x + 250, y + 250), "Sección de Poincaré"},
        {FRACTUS_APP_RECT(x + 254, y + 230, x + 398, y + 250), "Espacio de fases continuo"}
    };
    int draw = 2 * (last_field + 1), cancel = draw + 1, buttons = cancel + 1;
    enum { MAP_BUTTONS = 2 * FRACTUS_APP_ARRAY_COUNT(fields->map) + 2 };
    fractus_app_menu_entry entries[MAP_BUTTONS];
    for (int i = 0; i < draw; ++i) {
        int left = x + 329 + 35 * (i % 2), top = y + 48 + 26 * (i / 2);
        if (duffing && i / 2 == 5) top = y + 260;
        entries[i] = (fractus_app_menu_entry){FRACTUS_APP_RECT(left, top, left + 30, top + 20), 8u, 0u, i % 2 ? "+" : "-"};
    }
    entries[draw] = (fractus_app_menu_entry){FRACTUS_APP_RECT(x + 194, y + 340, x + 294, y + 360), 8u, 0u, "Dibujar"};
    entries[cancel] = (fractus_app_menu_entry){FRACTUS_APP_RECT(x + 314, y + 340, x + 414, y + 360), 0u, 15u, "Cancelar"};
    fractus_ui_menu_option options[MAP_BUTTONS + 2 + FRACTUS_VIEW_CONTROLS];
    int selected = -1, cancelled = 0, panel_editing;
    fractus_app_build_options_from_entries(options, entries, buttons);
    int panel_start = buttons + (duffing ? 2 : 0);
    if (duffing) {
        options[buttons].bounds = modes[0].bounds;
        options[buttons + 1].bounds = modes[1].bounds;
    }
    size_t count = panel_start + fractus_attractor_panel_options(&fields->panel, options + panel_start);
    int active = fractus_ui_active_menu_index(ui, options, count);
    if (fractus_app_render_attractors_base(fb, fonts, &dialog_2d, method, -1) != FRACTUS_STATUS_OK ||
        fractus_attractor_panel_draw(&fields->panel, fb, fonts, ui, active - panel_start,
            FRACTUS_FLOW_PROJECTION_XY, &panel_editing) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb, fonts, entries, buttons, active < buttons ? active : -1) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    int exponent = read_map_exponent(&fields->map[last]);
    uint64_t points = 1;
    if (exponent) {
        char label[64];
        for (int i = 0; i < exponent; ++i) points *= 10;
        int pos = snprintf(label, sizeof(label), "10^%d = ", exponent);
        for (int i = 0; i <= exponent; ++i) {
            if (i && (exponent + 1 - i) % 3 == 0) label[pos++] = '.';
            label[pos++] = i == 0 ? '1' : '0';
        }
        strcpy(label + pos, " puntos");
        (void)fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, x + 133, y + 68 + 26 * last, 7u, label);
    } else if (!fields->map[last].editing) {
        (void)fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, x + 133, y + 74 + 26 * last, 4u,
            "Introduzca un entero de 2 a 12.");
    }
    if (duffing) {
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, x + 133, y + 212, 0u,
                "Representación") != FRACTUS_STATUS_OK ||
            fractus_ui_draw_radio_list(fb, fonts, modes, 2, fields->duffing_continuous,
                active >= buttons && active < panel_start ? active - buttons : -1) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
    }
    if (fields->map_error && exponent) {
        (void)fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, x + 133, y + 290, 4u,
            "Revise los valores. Órbita no válida.");
    }
    int click = ui->release_pending && ui->release_event.buttons.left;
    for (int i = 0; i <= last_field; ++i) {
        fractus_ui_numeric_field *field = &fields->map[i];
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, x + 133, field->bounds.y + 5,
                0u, labels[i]) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_numeric_field(fb, fonts, field) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        if (click) {
            field->editing = 0;
            if (fractus_ui_point_in_rect(ui->release_event.position, field->bounds)) {
                fields->map_error = 0;
                (void)fractus_ui_numeric_field_begin_edit(field);
            }
        } else if (field->editing) {
            int accepted = 0, discarded = 0;
            (void)fractus_ui_numeric_field_handle_input(field, ui, fonts, &accepted, &discarded);
            if (discarded || accepted) {
                return FRACTUS_STATUS_OK;
            }
        }
    }
    if (click && fractus_ui_point_in_rect(ui->release_event.position,
            selected_bounds(&dialog_2d, method))) {
        *view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
        return FRACTUS_STATUS_OK;
    }
    if (panel_editing || !fractus_ui_menu(ui, options, count, &selected, &cancelled)) {
        return FRACTUS_STATUS_OK;
    }
    if (cancelled || selected == cancel) {
        *view = FRACTUS_APP_VIEW_ATTRACTORS_2D_MENU;
        return FRACTUS_STATUS_OK;
    }
    if (selected >= buttons) {
        if (selected < panel_start) fields->duffing_continuous = selected - buttons;
        else fractus_attractor_panel_action(&fields->panel, selected - panel_start);
        return FRACTUS_STATUS_OK;
    }
    fractus_attractor_2d_params pending = *params;
    if (!exponent) return FRACTUS_STATUS_OK;
    if (fractus_ui_numeric_field_get_float(&fields->map[0], &pending.a) != FRACTUS_STATUS_OK ||
        fractus_ui_numeric_field_get_float(&fields->map[1], &pending.b) != FRACTUS_STATUS_OK ||
        (has_cd && (fractus_ui_numeric_field_get_float(&fields->map[2], &pending.c) != FRACTUS_STATUS_OK ||
                fractus_ui_numeric_field_get_float(&fields->map[3], &pending.d) != FRACTUS_STATUS_OK)) ||
        (icon && (fractus_ui_numeric_field_get_float(&fields->map[4], &pending.omega) != FRACTUS_STATUS_OK ||
                  fractus_ui_numeric_field_get_int(&fields->map[5], &pending.symmetry) != FRACTUS_STATUS_OK)) ||
        (gm && fractus_ui_numeric_field_get_float(&fields->map[2], &pending.mu) != FRACTUS_STATUS_OK)) {
        fields->map_error = 1;
        return FRACTUS_STATUS_OK;
    }
    if (duffing) {
        pending.continuous = fields->duffing_continuous;
        if (fractus_ui_numeric_field_get_float(&fields->map[5], &pending.phase_deg) != FRACTUS_STATUS_OK) {
            fields->map_error = 1;
            return FRACTUS_STATUS_OK;
        }
    }
    pending.iterations = points;
    fields->map_error = 0;
    if (selected == draw) {
        if (!fractus_attractor_panel_read(&fields->panel, &pending.window)) return FRACTUS_STATUS_OK;
        if (fractus_map_valid(&pending)) {
            *params = pending;
            *view = FRACTUS_APP_VIEW_ATTRACTOR_2D;
        } else {
            fields->map_error = 1;
        }
    } else if (selected >= 0 && selected < draw) {
        int index = selected / 2;
        int direction = selected % 2 ? 1 : -1;
        double coefficients[] = {pending.a, pending.b, gm ? pending.mu : pending.c, pending.d, pending.omega};
        double value;
        if (index == last) {
            value = fractus_app_clamp_i32(exponent + direction,
                FRACTUS_MAP_MIN_EXPONENT, FRACTUS_MAP_MAX_EXPONENT);
        } else if (icon && index == 5) {
            value = fractus_app_clamp_i32(pending.symmetry + direction, FRACTUS_ICON_MIN_ORDER, FRACTUS_ICON_MAX_ORDER);
        } else if (duffing && index == 5) {
            value = fractus_app_clamp_f64(pending.phase_deg + direction, 0, 360);
        } else if (duffing) {
            value = fractus_app_clamp_f64(coefficients[index] + direction * 0.01,
                duffing_min[index], duffing_max[index]);
        } else {
            double limit = icon ? 20.0 : has_cd ? 5.0 : 2.0;
            int contraction = ikeda && index == 0;
            value = fractus_app_clamp_f64(coefficients[index] + direction * ((gm || tinkerbell) ? 0.001 : 0.01),
                contraction ? 0.0 : -limit, contraction ? 1.0 : limit);
        }
        init_map_field(&fields->map[index], index, value, params->kind);
    }
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_attractors_config_view(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_attractor_3d_params *flow_params,
    fractus_attractor_3d_params *flow_pending,
    fractus_attractor_2d_params *map_params,
    fractus_app_attractor_fields *attractor_fields,
    fractus_app_attractor_method *selected_method,
    fractus_app_view *view)
{
    if (!framebuffer || !fonts || !ui || !map_params || !attractor_fields || !selected_method || !view) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (*selected_method == FRACTUS_APP_ATTRACTOR_METHOD_HENON || *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_IKEDA ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_PETER_DE_JONG ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_LOZI ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_DUFFING ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_SVENSSON ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_PICKOVER ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_TINKERBELL) {
        return run_map_config(framebuffer, fonts, ui, map_params, attractor_fields, view);
    }

    if (*selected_method == FRACTUS_APP_ATTRACTOR_METHOD_LORENZ ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_DADRAS ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_CHEN ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_DUFFING_3D ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_CHUA ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_HALVORSEN ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_THOMAS ||
        *selected_method == FRACTUS_APP_ATTRACTOR_METHOD_AIZAWA) {
        return fractus_app_run_flow_config_view(
            framebuffer,
            fonts,
            ui,
            flow_params,
            flow_pending,
            &attractor_fields->flow,
            &attractor_fields->panel,
            view);
    }

    *view = FRACTUS_APP_VIEW_MAIN_MENU;
    return FRACTUS_STATUS_OK;
}
