#include "app/mountains.h"
#include "app/app.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

enum {
    FIELD_WIDTH = 48, ROW = 26, INSET = FRACTUS_UI_STEP_INSET,
    INSET_X = 17, LEFT = 21 + INSET_X, LEFT_END = LEFT + 130,
    RADIO_WIDTH = LEFT_END - LEFT - 2*INSET,
    CENTRE = LEFT_END + 8, CENTRE_END = 420 - INSET_X,
    FIRST_Y = 47 + 16
};

static const fractus_ui_radio_option modes[] = {
    {{LEFT + INSET,FIRST_Y,RADIO_WIDTH,20},"Mapa de alturas"},
    {{LEFT + INSET,FIRST_Y + ROW,RADIO_WIDTH,20},"Malla"},
    {{LEFT + INSET,FIRST_Y + 2*ROW,RADIO_WIDTH,20},"Superficie"},
    {{LEFT + INSET,FIRST_Y + 3*ROW,RADIO_WIDTH,20},"Superficie iluminada"}
};
static const fractus_ui_radio_option palettes[] = {
    {{LEFT + INSET,195,RADIO_WIDTH,20},"Natural"},
    {{LEFT + INSET,219,RADIO_WIDTH,20},"Actual de Fractus"}
};

typedef struct field_spec {
    const char *label;
    int y,lo,hi;
    double step;
} field_spec;

static const field_spec specs[] = {
    {"Semilla",FIRST_Y,0,999999,1},
    {"Nivel (4-12)",FIRST_Y + ROW,4,12,1},
    {"Rugosidad (0.1-1)",FIRST_Y + 2*ROW,0,1,0.1},
    {"Altura (0.1-3)",FIRST_Y + 3*ROW,0,3,0.1},
    {"Mar (0-100 %)",FIRST_Y + 4*ROW,0,100,1},
    {"Nieve (0-100 %)",FIRST_Y + 5*ROW,0,100,1},
    {NULL,0,-180,180,1},
    {NULL,0,-180,180,1},
    {NULL,0,-180,180,1}
};

static fractus_rect_i32 field_layout(int i, fractus_ui_button buttons[2])
{
    int y = specs[i].y;
    if (i < 6) return fractus_ui_stepper_layout(CENTRE_END, y, FIELD_WIDTH, buttons);
    return fractus_angle_bounds(i-6,-INSET_X);
}

static void set_field(fractus_mountain_dialog *d, int i, double value)
{
    const field_spec *f = &specs[i];
    fractus_rect_i32 box = field_layout(i, NULL);
    if (i == 2 || i == 3 || i >= 6)
        fractus_ui_numeric_field_init_float(&d->fields[i],box,value,i >= 6 ? -180 : 0.1,f->hi,1);
    else fractus_ui_numeric_field_init_int(&d->fields[i],box,(int)value,f->lo,f->hi);
}

void fractus_mountains_open(fractus_mountain_dialog *d)
{
    d->draft = d->saved;
    if (!d->draft.level) d->draft = (fractus_mountain_params){
        .seed=(int)(time(NULL)%1000000),.level=10,.sea=25,.snow=80,.mode=FRACTUS_TERRAIN_LIT,
        .natural=1,.roughness=0.6,.height=1,.angles={35,30,0},.projection=FRACTUS_FLOW_PROJECTION_CUSTOM};
    fractus_mountain_params *p = &d->draft;
    double values[] = {p->seed,p->level,p->roughness,p->height,p->sea,p->snow,
        p->angles[0],p->angles[1],p->angles[2]};
    for (int i = 0; i < 9; ++i) set_field(d,i,values[i]);
    fractus_attractor_window w = p->window;
    if (!w.enabled) w = (fractus_attractor_window){1,-1.5,1.5,-1.5,1.5};
    fractus_attractor_panel_init(&d->panel,w,0,p->projection,47,407,-INSET_X);
    if (d->saved.level) memcpy(d->panel.custom_angles,d->saved_angles,sizeof d->saved_angles);
    d->panel.manual = p->window.enabled;
    d->panel.terrain = 1;
    d->dragging = d->error = 0;
}

static int read_fields(fractus_mountain_dialog *d)
{
    fractus_mountain_params *p = &d->draft;
    int32_t *ints[] = {&p->seed,&p->level,NULL,NULL,&p->sea,&p->snow};
    for (int i = 0; i < 9; ++i) {
        if (i < 6 && ints[i]) {
            if (fractus_ui_numeric_field_get_int(&d->fields[i],ints[i]) != FRACTUS_STATUS_OK) return 0;
            if (!d->fields[i].editing) set_field(d,i,*ints[i]);
        } else {
            double *v = i == 2 ? &p->roughness : i == 3 ? &p->height : &p->angles[i-6];
            double value;
            if (fractus_ui_numeric_field_get_float(&d->fields[i],&value) != FRACTUS_STATUS_OK) return 0;
            if (i >= 6 && value != *v) p->projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            *v = value;
            if (!d->fields[i].editing) set_field(d,i,*v);
        }
    }
    return 1;
}

static int rotate(fractus_mountain_dialog *d, fractus_ui_context *ui)
{
    if (ui->press_pending && fractus_ui_point_in_rect(ui->press_event.position,fractus_projection_box(-INSET_X))) {
        d->dragging = ui->press_event.buttons.right ? 2 : 1;
        d->origin = ui->press_event.position;
        memcpy(d->start,d->draft.angles,sizeof d->start);
        ui->active_menu_valid = 0;
    }
    if (!d->dragging) return 0;
    if (!ui->buttons_down.left && !ui->buttons_down.right) {
        d->dragging = 0;
        return 1;
    }
    double dx = (ui->pointer_position.x-d->origin.x)*1.5, dy = (ui->pointer_position.y-d->origin.y)*1.5;
    d->draft.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
    if (d->dragging == 1) {
        d->draft.angles[0] = remainder(d->start[0]-dy,360);
        d->draft.angles[1] = remainder(d->start[1]+dx,360);
    } else d->draft.angles[2] = remainder(d->start[2]+dx,360);
    for (int i = 0; i < 3; ++i) set_field(d,i+6,d->draft.angles[i]);
    return 1;
}

fractus_status fractus_app_mountains(fractus_mountain_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view)
{
    enum { DRAW, CANCEL, STEPS, MODES=STEPS+12, PALETTES=MODES+4, PROJECTION=PALETTES+2 };
    fractus_ui_button buttons[MODES] = {
        {FRACTUS_APP_RECT(210,433,310,453),8,0,"Dibujar"},
        {FRACTUS_APP_RECT(330,433,430,453),0,15,"Cancelar"}
    };
    fractus_ui_menu_option options[PROJECTION+4+FRACTUS_VIEW_CONTROLS];
    for (int i = 0; i < 6; ++i) field_layout(i, &buttons[STEPS + 2*i]);
    fractus_app_build_options_from_entries(options,buttons,MODES);
    for (int i = 0; i < 4; ++i) options[MODES+i].bounds = modes[i].bounds;
    for (int i = 0; i < 2; ++i) options[PALETTES+i].bounds = palettes[i].bounds;
    int spatial = d->draft.mode != FRACTUS_TERRAIN_MAP;
    int panel = PROJECTION + (spatial ? 4 : 0);
    fractus_ui_radio_option projections[4];
    if (spatial) {
        for (int i = 0; i < 4; ++i) {
            projections[i] = fractus_projection_options[i];
            projections[i].bounds.x -= INSET_X;
            options[PROJECTION+i].bounds = projections[i].bounds;
        }
    }
    int total = panel+(int)fractus_attractor_panel_options(&d->panel,options+panel);
    int active = fractus_ui_active_menu_index(ui,options,total);
    if (fractus_app_render_main_menu(fb,fonts,-1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(fb,16+INSET_X,15,623-INSET_X,463) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_ARIAL,320,19,15,
            "Montañas fractales de Fournier, Fussell y Carpenter") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,LEFT,47,LEFT_END,171,8,0,"Representación") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,LEFT,179,LEFT_END,249,8,0,"Paleta") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,CENTRE,47,CENTRE_END,407,8,0,"Parámetros del terreno") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb,fonts,modes,4,d->draft.mode,active-MODES) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb,fonts,palettes,2,!d->draft.natural,active-PALETTES) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb,fonts,buttons,MODES,active) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
    if (spatial && (fractus_draw_projection_panel(fb, fonts, &d->panel,d->draft.angles[0],d->draft.angles[1],d->draft.angles[2]) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb,fonts,projections,4,d->draft.projection,active-PROJECTION) != FRACTUS_STATUS_OK))
        return FRACTUS_STATUS_ERROR;
    char info[64];
    int side = (1 << d->draft.level)+1;
    snprintf(info,sizeof info,"Malla de %d x %d puntos",side,side);
    fractus_ui_draw_text_left(fb,fonts,FRACTUS_FONT_SMALL,CENTRE + INSET,407-10-fonts->faces[FRACTUS_FONT_SMALL].glyph_height,7,info);
    fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_SMALL,320,415,d->error ? 4 : 0,
        d->error ? "Revisa los valores del terreno." : "Con la misma semilla, nivel y rugosidad se reproduce el mismo terreno");
    int editing = 0;
    if (fractus_attractor_panel_draw(&d->panel,fb,fonts,ui,active-panel,
            spatial ? d->draft.projection : FRACTUS_FLOW_PROJECTION_XY,&editing) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    for (int i = 0; i < (spatial ? 9 : 6); ++i) {
        fractus_ui_numeric_field *field = &d->fields[i];
        if (i < 6) fractus_ui_draw_text_left(fb,fonts,FRACTUS_FONT_SMALL,CENTRE + INSET,
            field->bounds.y+5,0,specs[i].label);
        fractus_ui_draw_numeric_field(fb,fonts,field);
        if (ui->release_pending && ui->release_event.buttons.left) {
            field->editing = 0;
            if (fractus_ui_point_in_rect(ui->release_event.position,field->bounds))
                fractus_ui_numeric_field_begin_edit(field);
        } else if (field->editing && !editing) {
            int accepted = 0, cancelled = 0;
            fractus_ui_numeric_field_handle_input(field,ui,fonts,&accepted,&cancelled);
            if (accepted || cancelled) { d->error = !read_fields(d); return FRACTUS_STATUS_OK; }
        }
    }
    if (editing || (spatial && rotate(d,ui))) return FRACTUS_STATUS_OK;
    if (ui->release_pending && ui->release_event.buttons.left) d->error = !read_fields(d);
    int selected, cancelled;
    if (!fractus_ui_menu(ui,options,total,&selected,&cancelled)) return FRACTUS_STATUS_OK;
    if (cancelled || selected == CANCEL) *view = FRACTUS_APP_VIEW_MAIN_MENU;
    else if (selected == DRAW) {
        d->error = !read_fields(d);
        if (!d->error && fractus_attractor_panel_read(&d->panel,&d->draft.window)) {
            d->saved = d->draft;
            memcpy(d->saved_angles,d->draft.projection == FRACTUS_FLOW_PROJECTION_CUSTOM ?
                d->draft.angles : d->panel.custom_angles,sizeof d->saved_angles);
            *view = FRACTUS_APP_VIEW_MOUNTAINS;
        }
    } else if (selected >= panel) fractus_attractor_panel_action(&d->panel,selected-panel);
    else if (selected >= PROJECTION) {
        double *a = d->draft.angles;
        fractus_select_projection(&d->panel,&d->draft.projection,(fractus_flow_projection)(selected-PROJECTION),a,a+1,a+2);
        for (int i = 0; i < 3; ++i) set_field(d,i+6,a[i]);
    } else if (selected >= PALETTES) d->draft.natural = selected == PALETTES;
    else if (selected >= MODES) d->draft.mode = selected-MODES;
    else {
        int i = (selected-STEPS)/2;
        double values[] = {d->draft.seed,d->draft.level,d->draft.roughness,d->draft.height,d->draft.sea,d->draft.snow};
        double v = values[i]+(selected%2 ? 1 : -1)*specs[i].step;
        set_field(d,i,fmax(i==2 || i==3 ? 0.1 : specs[i].lo,fmin(v,specs[i].hi)));
        d->error = !read_fields(d);
    }
    return FRACTUS_STATUS_OK;
}
