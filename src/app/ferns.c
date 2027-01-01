#include "app/ferns.h"
#include "app/app.h"
#include <stdio.h>

const char *const fractus_fern_names[FERN_COUNT] = {"Barnsley", "Cyclosorus"};
const char *const fractus_fern_palettes[FERN_PALETTES] = {"Natural", "Por transformación", "Actual de Fractus", "Por profundidad"};
static const int palette_order[] = {FERN_NATURAL, FERN_MAPS, FERN_DEPTH, FERN_FRACTUS};
static const struct { const char *label; int y, min, max; } fields[] = {
    {"Puntos (exponente 2-12)",145,2,12},
    {"Semilla (0-999999)",191,0,999999},
    {"Curvatura (-100-100)",217,-100,100},
    {"Anchura (25-200 %)",243,25,200}
};

static void select_model(fractus_fern_dialog *d, int model)
{
    d->draft = d->saved[model].exponent ? d->saved[model] : fractus_fern_preset(model);
    const fractus_fern_params *p = &d->draft;
    int values[] = {p->exponent,p->seed,p->bend,p->width_percent};
    for (int i = 0; i < 4; ++i)
        fractus_ui_numeric_field_init_int(&d->fields[i],fractus_ui_stepper_layout(420,fields[i].y,60,NULL),
            values[i],fields[i].min,fields[i].max);
    fractus_attractor_window window = p->window;
    if (!window.enabled) window = (fractus_attractor_window){1,-4,4,-1,11};
    fractus_attractor_panel_init(&d->panel,window,1,FRACTUS_FLOW_PROJECTION_XY,129,325);
    d->panel.manual = p->window.enabled;
    d->panel.step = .1;
    d->panel.fern = 1;
    d->error = 0;
}

static int read_fields(fractus_fern_dialog *d)
{
    fractus_fern_params *p = &d->draft;
    int32_t *values[] = {&p->exponent,&p->seed,&p->bend,&p->width_percent};
    for (int i = 0; i < 4; ++i)
        if (fractus_ui_numeric_field_get_int(&d->fields[i],values[i]) != FRACTUS_STATUS_OK) return 0;
    return 1;
}

fractus_status fractus_app_ferns(fractus_fern_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view)
{
    enum { DRAW, CANCEL, MODELS, COLORS=MODELS+FERN_COUNT, STEPS=COLORS+FERN_PALETTES, PANEL=STEPS+8 };
    int configuring = *view == FRACTUS_APP_VIEW_FERN_CONFIG;
    fractus_fern_params *p = &d->draft;
    fractus_ui_button buttons[COLORS] = {
        {FRACTUS_APP_RECT(210,351,310,371),8,configuring ? 0 : 7,"Dibujar"},
        {FRACTUS_APP_RECT(330,351,430,371),0,15,"Cancelar"}
    };
    for (int i = 0; i < FERN_COUNT; ++i)
        buttons[MODELS+i] = (fractus_ui_button){{31,145+24*i,111,20},8,
            configuring && p->model != i ? 7 : 0,fractus_fern_names[i]};
    fractus_ui_menu_option options[PANEL+FRACTUS_VIEW_CONTROLS];
    fractus_app_build_options_from_entries(options,buttons,COLORS);
    fractus_ui_stepper rows[4];
    fractus_ui_radio_option colors[FERN_PALETTES];
    int total = COLORS, palette_index = 0;
    if (configuring) {
        for (int i = 0; i < FERN_COUNT; ++i)
            if (i != p->model) options[MODELS+i].bounds = (fractus_rect_i32){0};
        for (int i = 0; i < FERN_PALETTES; ++i) {
            colors[i] = (fractus_ui_radio_option){{31,223+24*i,111,20},fractus_fern_palettes[palette_order[i]]};
            if (palette_order[i] == p->palette) palette_index = i;
            options[COLORS+i].bounds = colors[i].bounds;
        }
        for (int i = 0; i < 4; ++i) {
            if (fractus_ui_stepper_init(&rows[i],&d->fields[i],fields[i].label,159,420,fields[i].y,60,1)
                != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
            fractus_ui_stepper_options(&rows[i],options+STEPS+2*i);
        }
        total = PANEL+(int)fractus_attractor_panel_options(&d->panel,options+PANEL);
    } else options[DRAW].bounds = (fractus_rect_i32){0};
    int active = fractus_ui_active_menu_index(ui,options,total);
    const char *tip = !configuring ? "Selecciona el modelo que quieres configurar." :
        d->panel.error ? "Revisa los límites. Mínimo < máximo." :
        d->error ? "Revisa los parámetros del helecho." :
        p->palette == FERN_DEPTH ? "Cada aplicación consecutiva de la segunda transformación aumenta un nivel de profundidad." :
        "Con la misma semilla se reproduce la misma secuencia de transformaciones.";
    if (fractus_app_render_main_menu(fb,fonts,-1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(fb,16,97,623,381) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_ARIAL,320,101,15,"Helechos de Michael F. Barnsley") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,21,129,151,199,8,0,"Modelo") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb,fonts,buttons,2,active) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb,fonts,buttons+MODELS,FERN_COUNT,configuring ? p->model : active-MODELS) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_SMALL,320,333,
            configuring && (d->error || d->panel.error) ? 4 : 0,tip) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    if (configuring) {
        int editing;
        char count[48];
        int pos = snprintf(count,sizeof count,"10^%d = 1",p->exponent);
        for (int i = p->exponent; i > 0; --i) {
            if (i%3 == 0) count[pos++] = '.';
            count[pos++] = '0';
        }
        snprintf(count+pos,sizeof count-pos," puntos");
        if (fractus_ui_draw_group_box(fb,fonts,21,207,151,325,8,0,"Coloración") != FRACTUS_STATUS_OK ||
            fractus_ui_draw_radio_list(fb,fonts,colors,FERN_PALETTES,palette_index,active-COLORS) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_group_box(fb,fonts,159,129,420,325,8,0,"Parámetros del modelo") != FRACTUS_STATUS_OK ||
            fractus_ui_draw_text_left(fb,fonts,FRACTUS_FONT_SMALL,169,170,7,count) != FRACTUS_STATUS_OK ||
            fractus_attractor_panel_draw(&d->panel,fb,fonts,ui,active-PANEL,FRACTUS_FLOW_PROJECTION_XY,&editing)
                != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
        for (int i = 0; i < 4; ++i) {
            if (fractus_ui_draw_stepper(fb,fonts,&rows[i],active-STEPS-2*i) != FRACTUS_STATUS_OK)
                return FRACTUS_STATUS_ERROR;
            fractus_ui_numeric_field *field = &d->fields[i];
            if (ui->release_pending && ui->release_event.buttons.left) {
                field->editing = 0;
                if (fractus_ui_point_in_rect(ui->release_event.position,field->bounds))
                    fractus_ui_numeric_field_begin_edit(field);
            } else if (field->editing && !editing) {
                int accepted = 0, discarded = 0;
                fractus_ui_numeric_field_handle_input(field,ui,fonts,&accepted,&discarded);
                if (accepted || discarded) { d->error = !read_fields(d); return FRACTUS_STATUS_OK; }
            }
        }
        if (editing) return FRACTUS_STATUS_OK;
        if (ui->release_pending && ui->release_event.buttons.left) d->error = !read_fields(d);
    }
    int selected, cancelled;
    if (!fractus_ui_menu(ui,options,total,&selected,&cancelled)) return FRACTUS_STATUS_OK;
    if (cancelled || selected == CANCEL || (configuring && selected == MODELS+p->model))
        *view = configuring ? FRACTUS_APP_VIEW_FERN_MENU : FRACTUS_APP_VIEW_MAIN_MENU;
    else if (!configuring) {
        if (selected >= MODELS && selected < COLORS) {
            select_model(d,selected-MODELS);
            *view = FRACTUS_APP_VIEW_FERN_CONFIG;
        }
    } else if (selected == DRAW) {
        d->error = !read_fields(d);
        if (!d->error && fractus_attractor_panel_read(&d->panel,&p->window)) {
            d->saved[p->model] = *p;
            *view = FRACTUS_APP_VIEW_FERN;
        }
    } else if (selected >= PANEL) fractus_attractor_panel_action(&d->panel,selected-PANEL);
    else if (selected >= STEPS)
        d->error = fractus_ui_stepper_apply(&rows[(selected-STEPS)/2],(selected-STEPS)%2) != FRACTUS_STATUS_OK || !read_fields(d);
    else if (selected >= COLORS) p->palette = palette_order[selected-COLORS];
    return FRACTUS_STATUS_OK;
}
