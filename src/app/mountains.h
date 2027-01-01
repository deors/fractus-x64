#ifndef FRACTUS_APP_MOUNTAINS_H
#define FRACTUS_APP_MOUNTAINS_H
#include "app/attractor_view.h"
#include "core/mountains.h"

typedef struct fractus_mountain_dialog {
    fractus_mountain_params saved, draft;
    fractus_attractor_panel panel;
    fractus_ui_numeric_field fields[9];
    int dragging, error;
    fractus_point_i32 origin;
    double start[3], saved_angles[3];
    fractus_terrain terrain;
} fractus_mountain_dialog;

void fractus_mountains_open(fractus_mountain_dialog *d);
fractus_status fractus_app_mountains(fractus_mountain_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view);
#endif
