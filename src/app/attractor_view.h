#ifndef FRACTUS_APP_ATTRACTOR_VIEW_H
#define FRACTUS_APP_ATTRACTOR_VIEW_H

#include "app/commons.h"
#include "core/attractors.h"

#define FRACTUS_VIEW_CONTROLS 10
enum { FRACTUS_PROJECTION_TOP = 261, FRACTUS_PROJECTION_BOTTOM = 407,
       FRACTUS_ANGLE_LABEL_X = 519 };

typedef struct fractus_attractor_panel {
    fractus_ui_numeric_field limits[4];
    int top, bottom, offset_x;
    int manual;
    int curve;
    int terrain;
    int tree;
    int fern;
    int error_in_footer;
    int error;
    double custom_angles[3];
    double step;
    double range;
} fractus_attractor_panel;

extern const fractus_ui_radio_option fractus_projection_options[4];
fractus_rect_i32 fractus_projection_box(int offset_x);
fractus_rect_i32 fractus_angle_bounds(int axis, int offset_x);
fractus_status fractus_draw_projection_panel(fractus_framebuffer *fb, const fractus_font_library *fonts, const fractus_attractor_panel *panel,
    double rot_x, double rot_y, double rot_z);

void fractus_select_projection(fractus_attractor_panel *panel, fractus_flow_projection *current,
    fractus_flow_projection next, double *x, double *y, double *z);
const char *fractus_projection_axes(fractus_flow_projection projection);

void fractus_attractor_panel_init(fractus_attractor_panel *panel, fractus_attractor_window window,
    int wide_range, fractus_flow_projection projection, int top, int bottom, int offset_x);

size_t fractus_attractor_panel_options(const fractus_attractor_panel *panel, fractus_ui_menu_option *options);

fractus_status fractus_attractor_panel_draw(fractus_attractor_panel *panel, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, int active,
    fractus_flow_projection projection, int *editing);

void fractus_attractor_panel_action(fractus_attractor_panel *panel, int action);
int fractus_attractor_panel_read(fractus_attractor_panel *panel, fractus_attractor_window *window);

#endif
