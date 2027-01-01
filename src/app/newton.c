#include "app/newton.h"
#include "app/app.h"
#include <math.h>
#include <stdio.h>

enum { TOP = 75, BOTTOM = 379, FIRST = TOP+16 };
enum { DRAW, ANIMATE, CANCEL, MODELS, COLORS = MODELS+NEWTON_MODELS, STEPS = COLORS+NEWTON_MODES };
static const char *const models[NEWTON_MODELS] = {
    "Potencias", "Cúbica", "Polinomio de grado 6", "Polinomio de grado 8", "Polinomio complejo",
    "Seno", "Seno hiperbólico", "Potencia y seno",
    "Coseno", "Coseno hiperbólico", "Tangente", "Exponencial"
};
const char *const fractus_newton_modes[NEWTON_MODES] = {
    "Cuencas de atracción", "Velocidad de convergencia", "Número de iteraciones",
    "Argumento final", "Módulo final", "Tiempo de escape"
};
static const char *const labels[NEWTON_FIELDS] = {
    "Grado n (2-12)", "Parte real de a", "Parte imaginaria de a",
    "Parte real de c", "Parte imaginaria de c", "Iteraciones (1-1000)",
    "Exp. tolerancia (3-12)", "Radio de escape", "X mín.", "X máx.", "Y mín.", "Y máx."
};

static int visible_field(int i, int mode)
{
    if (i == NEWTON_PRECISION) return mode <= NEWTON_ITERATIONS;
    if (i == NEWTON_RADIUS) return mode == NEWTON_ESCAPE;
    return 1;
}

static int field_y(int i, int model)
{
    if (i == NEWTON_RADIUS) i = NEWTON_PRECISION;
    int row = i >= NEWTON_XMIN ? i-NEWTON_XMIN : i-(fractus_newton_has_exponent(model) ? NEWTON_DEGREE : NEWTON_REAL);
    return FIRST+26*row;
}

static void init_fields(fractus_newton_dialog *d, int model, fractus_size_u32 size)
{
    double y = model == NEWTON_COMPLEX ? 2.4 : model == NEWTON_OCTIC ? 2.2 : 1.5;
    if (model == NEWTON_SINE || model == NEWTON_COSINE) y = 4;
    if (model == NEWTON_SINH) y = 7;
    if (model == NEWTON_COSH) y = 9;
    if (model == NEWTON_POWER_SINE) y = 2.5;
    if (model == NEWTON_TANGENT) y = 1.2;
    if (model == NEWTON_EXP) y = 7.5;
    double x = size.height ? y*size.width/size.height : y*4/3;
    /* Frame two adjacent tangent roots and limit the divergent half-plane of exp. */
    const double three_half_pi = 4.71238898038469;
    double center = model == NEWTON_TANGENT ? three_half_pi : model == NEWTON_EXP ? x*.6 : 0;
    fractus_newton_params p = d->saved[model];
    if (!p.window.enabled) {
        p = (fractus_newton_params){.model=model,.c_real=fractus_newton_default_constant(model),.a_real=1,.iterations=80,.precision=6,.escape_radius=10,
            .degree=fractus_newton_has_exponent(model) ? 3 : fractus_newton_degrees[model],.window={1,center-x,center+x,-y,y}};
    }
    d->model = model;
    d->mode = p.mode;
    d->error = 0;
    double values[] = {p.degree,p.a_real,p.a_imag,p.c_real,p.c_imag,p.iterations,p.precision,p.escape_radius,
        p.window.xmin,p.window.xmax,p.window.ymin,p.window.ymax};
    for (int i = fractus_newton_has_exponent(model) ? NEWTON_DEGREE : NEWTON_REAL; i < NEWTON_FIELDS; ++i) {
        int right = i >= NEWTON_XMIN ? 618 : 405;
        fractus_rect_i32 r = fractus_ui_stepper_layout(right,field_y(i,model),FRACTUS_PLANE_FIELD_WIDTH,NULL);
        if (i == NEWTON_DEGREE || i == NEWTON_LIMIT || i == NEWTON_PRECISION) {
            int min = i == NEWTON_LIMIT ? 1 : i == NEWTON_DEGREE ? 2 : 3;
            int max = i == NEWTON_LIMIT ? 1000 : 12;
            fractus_ui_numeric_field_init_int(&d->fields[i],r,(int)values[i],min,max);
        } else {
            double limit = i >= NEWTON_RADIUS ? 1000 :
                (i == NEWTON_C_REAL || i == NEWTON_C_IMAG) ? fractus_newton_constant_limit(model) : 5;
            fractus_ui_numeric_field_init_float(&d->fields[i],r,values[i],i == NEWTON_RADIUS ? .1 : -limit,limit,FRACTUS_PLANE_DECIMALS);
        }
    }
}

static int accept_fields(fractus_newton_dialog *d)
{
    fractus_newton_params p = {.model=d->model,.mode=d->mode,.window.enabled=1,
        .degree=fractus_newton_degrees[d->model]};
    fractus_ui_numeric_field *f = d->fields;
    if (fractus_ui_numeric_field_get_int(f+NEWTON_PRECISION,&p.precision) != FRACTUS_STATUS_OK) {
        if (visible_field(NEWTON_PRECISION,d->mode)) return 0;
        p.precision = 6;
    }
    if (fractus_ui_numeric_field_get_float(f+NEWTON_RADIUS,&p.escape_radius) != FRACTUS_STATUS_OK) {
        if (d->mode == NEWTON_ESCAPE) return 0;
        p.escape_radius = 10;
    }
    if ((fractus_newton_has_exponent(d->model) && fractus_ui_numeric_field_get_int(f+NEWTON_DEGREE,&p.degree) != FRACTUS_STATUS_OK) ||
        fractus_ui_numeric_field_get_int(f+NEWTON_LIMIT,&p.iterations) != FRACTUS_STATUS_OK ||
        fractus_ui_numeric_field_get_float(f+NEWTON_REAL,&p.a_real) != FRACTUS_STATUS_OK ||
        fractus_ui_numeric_field_get_float(f+NEWTON_IMAG,&p.a_imag) != FRACTUS_STATUS_OK) return 0;
    if (fractus_ui_numeric_field_get_float(f+NEWTON_C_REAL,&p.c_real) != FRACTUS_STATUS_OK ||
        fractus_ui_numeric_field_get_float(f+NEWTON_C_IMAG,&p.c_imag) != FRACTUS_STATUS_OK) return 0;
    double *bounds[] = {&p.window.xmin,&p.window.xmax,&p.window.ymin,&p.window.ymax};
    for (int i = 0; i < 4; ++i)
        if (fractus_ui_numeric_field_get_float(f+NEWTON_XMIN+i,bounds[i]) != FRACTUS_STATUS_OK) return 0;
    if (!fractus_newton_valid(&p)) return 0;
    d->saved[d->model] = p;
    return 1;
}

static void format_lhs(char *text, size_t size, int model, int degree)
{
    static const char *const lhs[NEWTON_MODELS] = {
        "z^n", "z^3 - 2z", "z^6 + z^3", "z^8 + 15z^4", "z^5 - 3iz^3 - (5 + 2i)z^2 + 3z",
        "sin(z)", "sinh(z)", "z^n sin(z)", "cos(z)", "cosh(z)", "tan(z)", "exp(z)"
    };
    if (degree && fractus_newton_has_exponent(model))
        snprintf(text,size,model == NEWTON_POWER ? "z^%d" : "z^%d sin(z)",degree);
    else snprintf(text,size,"%s",lhs[model]);
}

void fractus_newton_format_equation(char *text, size_t size, const fractus_newton_params *p)
{
    char lhs[48];
    format_lhs(lhs,sizeof lhs,p->model,p->degree);
    snprintf(text,size,"%s = c = %.3f %c %.3fi",lhs,p->c_real,p->c_imag < 0 ? '-' : '+',fabs(p->c_imag));
}

static fractus_status draw_parameters(fractus_newton_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, const fractus_ui_radio_option *colors, int active)
{
    char equation[96], tolerance[48] = "";
    int32_t k;
    fractus_newton_params preview = {.model=d->model};
    char formula[72];
    if ((!fractus_newton_has_exponent(d->model) ||
         fractus_ui_numeric_field_get_int(d->fields,&preview.degree) == FRACTUS_STATUS_OK) &&
        fractus_ui_numeric_field_get_float(d->fields+NEWTON_C_REAL,&preview.c_real) == FRACTUS_STATUS_OK &&
        fractus_ui_numeric_field_get_float(d->fields+NEWTON_C_IMAG,&preview.c_imag) == FRACTUS_STATUS_OK)
        fractus_newton_format_equation(formula,sizeof formula,&preview);
    else {
        char lhs[48];
        format_lhs(lhs,sizeof lhs,d->model,preview.degree);
        snprintf(formula,sizeof formula,"%s = c",lhs);
    }
    snprintf(equation,sizeof equation,"Ecuación: %s",formula);
    if (visible_field(NEWTON_PRECISION,d->mode) && fractus_ui_numeric_field_get_int(d->fields+NEWTON_PRECISION,&k) == FRACTUS_STATUS_OK)
        snprintf(tolerance,sizeof tolerance,"Tolerancia: 10^(-%d)",k);
    int note = BOTTOM-10-fonts->faces[FRACTUS_FONT_SMALL].glyph_height;
    if (fractus_ui_draw_group_box(fb,fonts,145,TOP,405,BOTTOM,8,0,"Parámetros de Newton-Raphson") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,413,TOP,618,198,8,0,"Encuadre inicial (X-Y)") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,413,206,618,BOTTOM,8,0,"Coloración") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_radio_list(fb,fonts,colors,NEWTON_MODES,d->mode,active-COLORS) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(fb,fonts,FRACTUS_FONT_SMALL,155,note-16,7,equation) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_left(fb,fonts,FRACTUS_FONT_SMALL,155,note,7,tolerance) != FRACTUS_STATUS_OK)
        return FRACTUS_STATUS_ERROR;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_newton(fractus_newton_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view, fractus_size_u32 size)
{
    int config = *view == FRACTUS_APP_VIEW_NEWTON_CONFIG;
    fractus_ui_button buttons[COLORS] = {
        {FRACTUS_APP_RECT(150,405,250,425),8,config ? 0 : 7,"Dibujar"},
        {FRACTUS_APP_RECT(270,405,370,425),8,7,"Animar"},
        {FRACTUS_APP_RECT(390,405,490,425),0,15,"Cancelar"}
    };
    for (int i = 0; i < NEWTON_MODELS; ++i)
        buttons[MODELS+i] = (fractus_ui_button){{29,TOP+11+24*i,101,21},8,
            config && d->model != i ? 7 : 0,models[i]};
    fractus_ui_menu_option options[STEPS+2*NEWTON_FIELDS] = {0};
    fractus_ui_stepper rows[NEWTON_FIELDS];
    fractus_ui_radio_option colors[NEWTON_MODES];
    for (int i = 0; i < COLORS; ++i)
        if (buttons[i].text_color != 7) options[i].bounds = buttons[i].bounds;
    int count = COLORS;
    int first = fractus_newton_has_exponent(d->model) ? NEWTON_DEGREE : NEWTON_REAL;
    if (config) {
        for (int i = 0; i < NEWTON_MODES; ++i) {
            colors[i] = (fractus_ui_radio_option){{423,222+24*i,186,20},fractus_newton_modes[i]};
            options[COLORS+i].bounds = colors[i].bounds;
        }
        count = STEPS;
        for (int i = first; i < NEWTON_FIELDS; ++i) {
            if (!visible_field(i,d->mode)) {
                count += 2;
                continue;
            }
            int xy = i >= NEWTON_XMIN;
            double step = xy || i == NEWTON_RADIUS || (i >= NEWTON_REAL && i <= NEWTON_C_IMAG) ? .1 : 1;
            const char *label = i == NEWTON_DEGREE && d->model == NEWTON_POWER_SINE ?
                "Exponente n (2-12)" : labels[i];
            if (fractus_ui_stepper_init(&rows[i],&d->fields[i],label,xy ? 413 : 145,xy ? 618 : 405,
                    field_y(i,d->model),FRACTUS_PLANE_FIELD_WIDTH,step) != FRACTUS_STATUS_OK)
                return FRACTUS_STATUS_ERROR;
            fractus_ui_stepper_options(&rows[i],options+count);
            count += 2;
        }
    }
    int active = fractus_ui_active_menu_index(ui,options,count);
    const char *tip = !config ? "Selecciona la ecuación que quieres configurar." :
        d->error ? "Revisa los parámetros. Cada mínimo debe ser menor que su máximo." :
        d->mode == NEWTON_ARGUMENT ? "El color indica el ángulo del punto tras completar todas las iteraciones." :
        d->mode == NEWTON_MODULUS ? "El color indica la distancia final al origen en escala logarítmica." :
        d->mode == NEWTON_ESCAPE ? "El color indica cuándo se supera el radio de escape (0.1-1000)." :
        d->model == NEWTON_OCTIC ? "Método clásico con a = 1 + 0i. Componentes de a entre -5 y 5 y de c entre -16 y 16." :
        "Con a = 1 + 0i se aplica el método clásico. Las componentes de a y c admiten valores entre -5 y 5.";
    if (fractus_app_render_main_menu(fb,fonts,-1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(fb,16,43,623,435) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_ARIAL,320,47,15,"Fractales de Newton-Raphson") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_group_box(fb,fonts,21,TOP,137,BOTTOM,8,0,"Ecuación") != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb,fonts,buttons,MODELS,active) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(fb,fonts,buttons+MODELS,NEWTON_MODELS,config ? d->model : active-MODELS) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(fb,fonts,FRACTUS_FONT_SMALL,320,387,config && d->error ? 4 : 0,tip)
            != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
    if (config) {
        int handled = 0;
        if (draw_parameters(d,fb,fonts,colors,active) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
        for (int i = first; i < NEWTON_FIELDS; ++i) {
            if (!visible_field(i,d->mode)) continue;
            fractus_ui_numeric_field *field = &d->fields[i];
            if (fractus_ui_draw_stepper(fb,fonts,&rows[i],active-STEPS-2*(i-first)) != FRACTUS_STATUS_OK)
                return FRACTUS_STATUS_ERROR;
            if (ui->release_pending && ui->release_event.buttons.left) {
                field->editing = 0;
                if (fractus_ui_point_in_rect(ui->release_event.position,field->bounds))
                    fractus_ui_numeric_field_begin_edit(field);
            } else if (field->editing && (ui->key_press_pending || ui->text_input_pending)) {
                fractus_ui_numeric_field_handle_input(field,ui,fonts,NULL,NULL);
                d->error = 0;
                handled = 1;
            }
        }
        if (handled) return FRACTUS_STATUS_OK;
    }
    int selected, cancelled;
    if (!fractus_ui_menu(ui,options,count,&selected,&cancelled)) return FRACTUS_STATUS_OK;
    if (cancelled || selected == CANCEL || (config && selected == MODELS+d->model))
        *view = config ? FRACTUS_APP_VIEW_NEWTON_MENU : FRACTUS_APP_VIEW_MAIN_MENU;
    else if (!config && selected >= MODELS && selected < MODELS+NEWTON_MODELS) {
        init_fields(d,selected-MODELS,size);
        *view = FRACTUS_APP_VIEW_NEWTON_CONFIG;
    } else if (config && selected == DRAW) {
        d->error = !accept_fields(d);
        if (!d->error) *view = FRACTUS_APP_VIEW_NEWTON;
    } else if (config && selected >= STEPS)
        d->error = fractus_ui_stepper_apply(&rows[first+(selected-STEPS)/2],(selected-STEPS)%2) != FRACTUS_STATUS_OK;
    else if (config && selected >= COLORS) {
        d->mode = selected-COLORS;
        d->error = 0;
    }
    return FRACTUS_STATUS_OK;
}
