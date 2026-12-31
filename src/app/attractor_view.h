#ifndef FRACTUS_APP_ATTRACTOR_VIEW_H
#define FRACTUS_APP_ATTRACTOR_VIEW_H

#include "app/commons.h"
#include "core/attractors.h"

#define FRACTUS_VIEW_CONTROLS 10
enum { FRACTUS_TREE_LEAVES_TOP = 261, FRACTUS_TREE_LEAVES_BOTTOM = 331 };

typedef struct fractus_attractor_panel {
    fractus_ui_numeric_field limits[4];
    int top, bottom;
    int manual;
    int curve;
    int terrain;
    int tree;
    int show_zoom_help;
    int error_in_footer;
    int error;
    double step;
    double range;
} fractus_attractor_panel;

extern const fractus_ui_radio_option fractus_projection_options[4];
void fractus_app_draw_3d_axes(fractus_framebuffer *framebuffer, const fractus_font_library *fonts,
    fractus_rect_i32 box, double rot_x, double rot_y, double rot_z, int is_active);

const char *fractus_projection_axes(fractus_flow_projection projection);

void fractus_attractor_panel_init(fractus_attractor_panel *panel, fractus_attractor_window window,
    int wide_range, fractus_flow_projection projection, int top, int bottom);

size_t fractus_attractor_panel_options(const fractus_attractor_panel *panel, fractus_ui_menu_option *options);

fractus_status fractus_attractor_panel_draw(fractus_attractor_panel *panel, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, int active,
    fractus_flow_projection projection, int *editing);

void fractus_attractor_panel_action(fractus_attractor_panel *panel, int action);
int fractus_attractor_panel_read(fractus_attractor_panel *panel, fractus_attractor_window *window);

#endif
