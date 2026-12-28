#ifndef FRACTUS_X64_APP_ATTRACTORS_H
#define FRACTUS_X64_APP_ATTRACTORS_H

#include "app/app.h"
#include "app/attractor_view.h"
#include "app/commons.h"
#include "core/attractors.h"

typedef enum fractus_app_attractor_method {
    FRACTUS_APP_ATTRACTOR_METHOD_NONE = -1,
    FRACTUS_APP_ATTRACTOR_METHOD_LORENZ = 0,
    FRACTUS_APP_ATTRACTOR_METHOD_HENON = 1,
    FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER = 2,
    FRACTUS_APP_ATTRACTOR_METHOD_IKEDA = 3,
    FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA = 4,
    FRACTUS_APP_ATTRACTOR_METHOD_AIZAWA = 5,
    FRACTUS_APP_ATTRACTOR_METHOD_PETER_DE_JONG = 6,
    FRACTUS_APP_ATTRACTOR_METHOD_PICKOVER = 7,
    FRACTUS_APP_ATTRACTOR_METHOD_TINKERBELL = 8,
    FRACTUS_APP_ATTRACTOR_METHOD_THOMAS = 9,
    FRACTUS_APP_ATTRACTOR_METHOD_SVENSSON = 10,
    FRACTUS_APP_ATTRACTOR_METHOD_LOZI = 11,
    FRACTUS_APP_ATTRACTOR_METHOD_HALVORSEN = 12,
    FRACTUS_APP_ATTRACTOR_METHOD_CHUA = 13,
    FRACTUS_APP_ATTRACTOR_METHOD_DUFFING = 14,
    FRACTUS_APP_ATTRACTOR_METHOD_DUFFING_3D = 15,
    FRACTUS_APP_ATTRACTOR_METHOD_CHEN = 16,
    FRACTUS_APP_ATTRACTOR_METHOD_DADRAS = 17,
    FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F = 18,
    FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY = 19,
    FRACTUS_APP_ATTRACTOR_METHOD_COUNT = 20
} fractus_app_attractor_method;

typedef enum fractus_app_flow_dialog_action {
    FRACTUS_APP_FLOW_SIGMA_DEC = 0,
    FRACTUS_APP_FLOW_SIGMA_INC,
    FRACTUS_APP_FLOW_RHO_DEC,
    FRACTUS_APP_FLOW_RHO_INC,
    FRACTUS_APP_FLOW_BETA_DEC,
    FRACTUS_APP_FLOW_BETA_INC,
    FRACTUS_APP_FLOW_DT_DEC,
    FRACTUS_APP_FLOW_DT_INC,
    FRACTUS_APP_FLOW_ITERATIONS_DEC,
    FRACTUS_APP_FLOW_ITERATIONS_INC,
    FRACTUS_APP_FLOW_PROJ_XZ,
    FRACTUS_APP_FLOW_PROJ_XY,
    FRACTUS_APP_FLOW_PROJ_YZ,
    FRACTUS_APP_FLOW_PROJ_3D,
    FRACTUS_APP_FLOW_DRAW,
    FRACTUS_APP_FLOW_CANCEL
} fractus_app_flow_dialog_action;

typedef struct fractus_app_flow_fields {
    fractus_flow_kind kind;
    fractus_ui_numeric_field coefficients[6];
    fractus_ui_numeric_field sigma;
    fractus_ui_numeric_field rho;
    fractus_ui_numeric_field beta;
    fractus_ui_numeric_field dt;
    fractus_ui_numeric_field iterations;
    fractus_ui_numeric_field rot_x;
    fractus_ui_numeric_field rot_y;
    fractus_ui_numeric_field rot_z;
    int is_dragging_3d;
    fractus_point_i32 drag_start_pos;
    double drag_start_rot_x;
    double drag_start_rot_y;
    double drag_start_rot_z;
} fractus_app_flow_fields;

typedef struct fractus_app_attractor_fields {
    fractus_ui_numeric_field map[7];
    int duffing_continuous;
    fractus_attractor_panel panel;
    int map_error;
    fractus_app_flow_fields flow;
} fractus_app_attractor_fields;

void fractus_app_init_flow_fields(
    fractus_app_flow_fields *fields,
    double sigma,
    double rho,
    double beta,
    double dt,
    uint32_t iterations,
    double rot_x,
    double rot_y,
    double rot_z);

const char *fractus_app_attractor_method_name(fractus_app_attractor_method method);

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
    fractus_app_view *view);

fractus_status fractus_app_run_attractors_config_view(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_attractor_3d_params *flow_params,
    fractus_attractor_3d_params *flow_pending,
    fractus_attractor_2d_params *map_params,
    fractus_app_attractor_fields *attractor_fields,
    fractus_app_attractor_method *selected_method,
    fractus_app_view *view);

#endif
