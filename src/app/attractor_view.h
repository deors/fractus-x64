#ifndef FRACTUS_APP_ATTRACTOR_VIEW_H
#define FRACTUS_APP_ATTRACTOR_VIEW_H

#include "app/commons.h"
#include "core/attractors.h"

#define FRACTUS_VIEW_CONTROLS 10

typedef struct fractus_attractor_panel {
    fractus_ui_numeric_field limits[4];
    int manual;
    int error;
    double step;
    double range;
} fractus_attractor_panel;

const char *fractus_projection_axes(fractus_lorenz_projection projection);

void fractus_attractor_panel_init(fractus_attractor_panel *panel, fractus_attractor_window window,
    int lorenz, fractus_lorenz_projection projection);

size_t fractus_attractor_panel_options(const fractus_attractor_panel *panel, fractus_ui_menu_option *options);

fractus_status fractus_attractor_panel_draw(fractus_attractor_panel *panel, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, int active,
    fractus_lorenz_projection projection, int *editing);

void fractus_attractor_panel_action(fractus_attractor_panel *panel, int action);
int fractus_attractor_panel_read(fractus_attractor_panel *panel, fractus_attractor_window *window);

#endif
