#include "app/honda.h"
#include "app/app.h"
#include <math.h>

const char *const fractus_honda_names[HONDA_COUNT] = {
    "Simétrico 2D", "Asimétrico 2D", "Arbusto 2D",
    "Monopódico 3D", "Simpódico 3D", "Arbusto 3D"
};

enum { LEVEL, RATIO1, RATIO2, ANGLE1, ANGLE2, WIDTH, VARIATION, BRANCHING, TERMINATION, SEED, DIVERGENCE, ROT_X, ROT_Y, ROT_Z };
static const struct { const char *label; double min, max, step; int precision; } specs[] = {
    {"Nivel (1-20)",1,20,1,0},
    {"Longitud 1 (0.10-0.99)",.10,.99,.01,2},
    {"Longitud 2 (0.10-0.99)",.10,.99,.01,2},
    {"Ángulo 1 (-90-90)",-90,90,1,1},
    {"Ángulo 2 (-90-90)",-90,90,1,1},
    {"Grosor (1-100)",1,100,1,0},
    {"Variación (0-100 %)",0,100,1,0},
    {"Ramificación (0-100 %)",0,100,1,0},
    {"Terminación (0-100 %)",0,100,1,0},
    {"Semilla (0-999999)",0,999999,1,0},
    {"Divergencia (0-360)",0,360,1,1},
    {NULL,-180,180,1,1},
    {NULL,-180,180,1,1},
    {NULL,-180,180,1,1}
};
enum { PANEL_TOP = 42, PANEL_BOTTOM = 412, FIRST_Y = PANEL_TOP + 16,
       MODEL_BOTTOM = 207, COLOR_TOP = MODEL_BOTTOM + 8, COLOR_Y = COLOR_TOP + 16 };
static const int palette_order[] = {
    HONDA_SPRING, HONDA_SUMMER, HONDA_AUTUMN, HONDA_WINTER, HONDA_SEASONS, HONDA_GENERATIONS, HONDA_FRACTUS
};
static const fractus_ui_radio_option foliage[HONDA_LEAF_COUNT] = {
    [HONDA_BARE] = {{169,364,56,20},"Sin hojas"},
    [HONDA_LANCEOLATE] = {{225,364,73,20},"Lanceoladas"},
    [HONDA_OVAL] = {{298,364,55,20},"Ovaladas"},
    [HONDA_LOBED] = {{353,364,58,20},"Lobuladas"}
};

const char *fractus_honda_palette_name(int palette)
{
    static const char *const names[HONDA_PALETTE_COUNT] = {
        [HONDA_SPRING]="Primavera", [HONDA_SUMMER]="Verano", [HONDA_AUTUMN]="Otoño",
        [HONDA_WINTER]="Invierno", [HONDA_SEASONS]="4 estaciones", [HONDA_GENERATIONS]="Por generación", [HONDA_FRACTUS]="Actual de Fractus"
    };
    return (unsigned)palette < HONDA_PALETTE_COUNT ? names[palette] : "";
}

const char *fractus_honda_leaf_name(int shape)
{
    return (unsigned)shape < HONDA_LEAF_COUNT ? foliage[shape].label : "";
}

static void set_field(fractus_honda_dialog *d, int i, double value)
{
    fractus_rect_i32 r = i < ROT_X ? fractus_ui_stepper_layout(420,FIRST_Y+26*i,60,NULL) :
        fractus_angle_bounds(i-ROT_X, 0);
    if (specs[i].precision)
        fractus_ui_numeric_field_init_float(&d->fields[i],r,value,specs[i].min,specs[i].max,specs[i].precision);
    else
        fractus_ui_numeric_field_init_int(&d->fields[i],r,(int)value,(int)specs[i].min,(int)specs[i].max);
}

static void select_model(fractus_honda_dialog *d, int model)
{
    d->draft = d->saved[model].level ? d->saved[model] : fractus_honda_preset(model);
    fractus_honda_params *p = &d->draft;
    double values[] = {p->level,p->ratio[0],p->ratio[1],p->angle[0],p->angle[1],p->width,
        p->variation,p->branching,p->termination,p->seed,p->divergence,p->rotation[0],p->rotation[1],p->rotation[2]};
    for (int i = 0; i <= ROT_Z; ++i) set_field(d,i,values[i]);
    fractus_attractor_window window = p->window;
    if (!window.enabled) window = (fractus_attractor_window){1,-4,4,-3,3};
    fractus_attractor_panel_init(&d->panel,window,1,p->projection,PANEL_TOP,PANEL_BOTTOM, 0);
    if (d->saved[model].level)
        memcpy(d->panel.custom_angles,d->saved_angles[model],sizeof d->panel.custom_angles);
    d->panel.manual = p->window.enabled;
    d->panel.tree = 1;
    d->dragging = d->error = 0;
}

static int read_fields(fractus_honda_dialog *d)
{
    fractus_honda_params *p = &d->draft;
    int32_t *ints[] = {&p->level,NULL,NULL,NULL,NULL,&p->width,&p->variation,&p->branching,&p->termination,&p->seed};
    double *reals[] = {NULL,&p->ratio[0],&p->ratio[1],&p->angle[0],&p->angle[1],NULL,NULL,NULL,NULL,NULL,
        &p->divergence,&p->rotation[0],&p->rotation[1],&p->rotation[2]};
    int count = p->model >= HONDA_MONOPODIAL ? ROT_Z+1 : DIVERGENCE;
    for (int i = 0; i < count; ++i) {
        if (reals[i]) {
            double value;
            if (fractus_ui_numeric_field_get_float(&d->fields[i],&value) != FRACTUS_STATUS_OK) return 0;
            if (i >= ROT_X && value != *reals[i]) p->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            *reals[i] = value;
        } else if (fractus_ui_numeric_field_get_int(&d->fields[i],ints[i]) != FRACTUS_STATUS_OK) return 0;
        if (!d->fields[i].editing) set_field(d,i,reals[i] ? *reals[i] : *ints[i]);
    }
    return 1;
}

static int rotate(fractus_honda_dialog *d, fractus_ui_context *ui)
{
    if (ui->press_pending && fractus_ui_point_in_rect(ui->press_event.position,fractus_projection_box(0))) {
        d->dragging = ui->press_event.buttons.right ? 2 : 1;
        d->origin = ui->press_event.position;
        memcpy(d->start,d->draft.rotation,sizeof d->start);
        ui->active_menu_valid = 0;
    }
    if (!d->dragging) return 0;
    if (!ui->buttons_down.left && !ui->buttons_down.right) {
        d->dragging = 0;
        return 1;
    }
    double dx = (ui->pointer_position.x-d->origin.x)*1.5;
    double dy = (ui->pointer_position.y-d->origin.y)*1.5;
    d->draft.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
    if (d->dragging == 1) {
        d->draft.rotation[0] = remainder(d->start[0]-dy,360);
        d->draft.rotation[1] = remainder(d->start[1]+dx,360);
    } else d->draft.rotation[2] = remainder(d->start[2]+dx,360);
    for (int i = 0; i < 3; ++i) set_field(d,ROT_X+i,d->draft.rotation[i]);
    return 1;
}

fractus_status fractus_app_honda(fractus_honda_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view)
{
    enum { DRAW, CANCEL, MODELS, COLORS=MODELS+HONDA_COUNT,
        LEAVES=COLORS+HONDA_PALETTE_COUNT, STEPS=LEAVES+HONDA_LEAF_COUNT };
    int configuring = *view == FRACTUS_APP_VIEW_HONDA_CONFIG;
    fractus_honda_params *p = &d->draft;
    int spatial = p->model >= HONDA_MONOPODIAL;
    int rows = configuring ? (spatial ? ROT_X : DIVERGENCE) : 0, projection = STEPS+2*rows;
    int panel = projection + (spatial ? 4 : 0);
    fractus_ui_button buttons[COLORS] = {
        {FRACTUS_APP_RECT(210,438,310,458),8,configuring ? 0 : 7,"Dibujar"},
        {FRACTUS_APP_RECT(330,438,430,458),0,15,"Cancelar"}
    };
    for (int i = 0; i < HONDA_COUNT; ++i)
        buttons[MODELS+i] = (fractus_ui_button){{29,FIRST_Y+24*i,115,21},8,
            configuring && i != p->model ? 7 : 0,fractus_honda_names[i]};
    fractus_ui_menu_option options[STEPS+2*ROT_X+4+FRACTUS_VIEW_CONTROLS];
    fractus_ui_radio_option palettes[HONDA_PALETTE_COUNT];
    int palette_index = 0;
    fractus_app_build_options_from_entries(options,buttons,COLORS);
    if (configuring) {
        for (int i = 0; i < HONDA_COUNT; ++i)
            if (i != p->model) options[MODELS+i].bounds = (fractus_rect_i32){0};
        for (int i = 0; i < HONDA_PALETTE_COUNT; ++i) {
            palettes[i] = (fractus_ui_radio_option){{31,COLOR_Y+24*i,110,20},fractus_honda_palette_name(palette_order[i])};
            if (palette_order[i] == p->palette) palette_index = i;
            options[COLORS+i].bounds = palettes[i].bounds;
        }
        for (int i = 0; i < HONDA_LEAF_COUNT; ++i) options[LEAVES+i].bounds = foliage[i].bounds;
    } else options[DRAW].bounds = (fractus_rect_i32){0};
    fractus_ui_stepper controls[ROT_X];
    for (int i = 0; i < rows; ++i) {
        if (fractus_ui_stepper_init(&controls[i],&d->fields[i],specs[i].label,159,420,
                FIRST_Y+26*i,60,specs[i].step) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
        fractus_ui_stepper_options(&controls[i],options+STEPS+2*i);
    }
    if (configuring && spatial)
        for (int i = 0; i < 4; ++i) options[projection+i].bounds = fractus_projection_options[i].bounds;
    int total = configuring ? panel+(int)fractus_attractor_panel_options(&d->panel,options+panel) : COLORS;
    int active = fractus_ui_active_menu_index(ui,options,total);
    int selected, cancelled;
    if (fractus_app_render_main_menu(fb,fonts,-1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(fb,16,10,623,468) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_ARIAL,320,14,15,"Árboles y arbustos de Hisao Honda") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,21,PANEL_TOP,151,MODEL_BOTTOM,8,0,"Modelo") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb,fonts,buttons,2,active) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb,fonts,buttons+MODELS,HONDA_COUNT,
            configuring ? p->model : active-MODELS) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    if (!configuring) {
        if (fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_SMALL,320,PANEL_BOTTOM+8,0,
                "Selecciona el modelo que quieres configurar.") != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
        if (fractus_ui_menu(ui,options,total,&selected,&cancelled)) {
            if (cancelled || selected == CANCEL) *view = FRACTUS_APP_VIEW_MAIN_MENU;
            else if (selected >= MODELS && selected < COLORS) {
                select_model(d,selected-MODELS);
                *view = FRACTUS_APP_VIEW_HONDA_CONFIG;
            }
        }
        return FRACTUS_STATUS_OK;
    }
    if (fractus_ui_draw_group_box(fb,fonts,21,COLOR_TOP,151,PANEL_BOTTOM,8,0,"Coloración") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(fb,fonts,FRACTUS_FONT_SMALL,169,347,0,"Tipo de hoja") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,159,PANEL_TOP,420,PANEL_BOTTOM,8,0,"Parámetros del modelo") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb,fonts,palettes,HONDA_PALETTE_COUNT,palette_index,active-COLORS) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb,fonts,foliage,HONDA_LEAF_COUNT,p->leaves,active-LEAVES) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    char count[40];
    if (d->count_level != p->level || d->count_seed != p->seed ||
        d->count_branching != p->branching || d->count_termination != p->termination) {
        d->segments = fractus_honda_segments(p);
        d->count_level = p->level;
        d->count_seed = p->seed;
        d->count_branching = p->branching;
        d->count_termination = p->termination;
    }
    unsigned segments = d->segments;
    if (segments >= 1000000)
        snprintf(count,sizeof count,"%u.%03u.%03u tramos",segments/1000000,segments/1000%1000,segments%1000);
    else if (segments >= 1000)
        snprintf(count,sizeof count,"%u.%03u tramos",segments/1000,segments%1000);
    else snprintf(count,sizeof count,"%u %s",segments,segments == 1 ? "tramo" : "tramos");
    int note_y = PANEL_BOTTOM-10-fonts->faces[FRACTUS_FONT_SMALL].glyph_height;
    fractus_ui_draw_text_left(fb,fonts,FRACTUS_FONT_SMALL,169,note_y,7,count);
    char dimension[48];
    snprintf(dimension,sizeof dimension,"Dimensión de similitud: %.3f",fractus_honda_dimension(p));
    fractus_ui_draw_text_left(fb,fonts,FRACTUS_FONT_SMALL,270,note_y,7,dimension);
    fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_SMALL,320,PANEL_BOTTOM+8,d->error ? 4 : 0,
        d->error ? "Revisa los valores del modelo." :
        p->palette == HONDA_SEASONS ? "Pulsa A para animar el crecimiento y las estaciones. Pulsa de nuevo para pausar o reanudar." :
        "Pulsa A en el dibujo para iniciar, pausar o reanudar el crecimiento.");
    if (spatial && (fractus_draw_projection_panel(fb,fonts,&d->panel,p->rotation[0],p->rotation[1],p->rotation[2]) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb,fonts,fractus_projection_options,4,p->projection,active-projection) != FRACTUS_STATUS_OK))
        return FRACTUS_STATUS_ERROR;
    int editing = 0;
    if (fractus_attractor_panel_draw(&d->panel,fb,fonts,ui,active-panel,
            p->projection,&editing) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    for (int i = 0; i < (spatial ? ROT_Z+1 : DIVERGENCE); ++i) {
        fractus_ui_numeric_field *field = &d->fields[i];
        if (i < rows) {
            if (fractus_ui_draw_stepper(fb,fonts,&controls[i],active-STEPS-2*i) != FRACTUS_STATUS_OK)
                return FRACTUS_STATUS_ERROR;
        } else {
            fractus_ui_draw_numeric_field(fb,fonts,field);
        }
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
    if (editing || (spatial && rotate(d,ui))) return FRACTUS_STATUS_OK;
    if (ui->release_pending && ui->release_event.buttons.left) d->error = !read_fields(d);
    if (!fractus_ui_menu(ui,options,total,&selected,&cancelled)) return FRACTUS_STATUS_OK;
    if (cancelled || selected == CANCEL || selected == MODELS+p->model)
        *view = FRACTUS_APP_VIEW_HONDA_MENU;
    else if (selected == DRAW) {
        d->error = !read_fields(d);
        if (!d->error && fractus_attractor_panel_read(&d->panel,&p->window)) {
            d->saved[p->model] = *p;
            memcpy(d->saved_angles[p->model],p->projection == FRACTUS_FLOW_PROJECTION_CUSTOM ?
                p->rotation : d->panel.custom_angles,sizeof p->rotation);
            *view = FRACTUS_APP_VIEW_HONDA;
        }
    } else if (selected >= panel) fractus_attractor_panel_action(&d->panel,selected-panel);
    else if (selected >= projection) {
        double *a = p->rotation;
        fractus_select_projection(&d->panel,&p->projection,(fractus_flow_projection)(selected-projection),a,a+1,a+2);
        for (int i = 0; i < 3; ++i) set_field(d,ROT_X+i,a[i]);
    } else if (selected >= STEPS) {
        int i = (selected-STEPS)/2;
        d->error = fractus_ui_stepper_apply(&controls[i],(selected-STEPS)%2) != FRACTUS_STATUS_OK || !read_fields(d);
    } else if (selected >= LEAVES) p->leaves = selected - LEAVES;
    else if (selected >= COLORS) p->palette = palette_order[selected-COLORS];
    return FRACTUS_STATUS_OK;
}
