#ifndef FRACTUS_APP_CURVES_H
#define FRACTUS_APP_CURVES_H

#include "app/attractor_view.h"
#include "core/curves.h"

typedef enum fractus_curve_kind {
    FRACTUS_CURVE_KOCH,
    FRACTUS_CURVE_TRIANGLE,
    FRACTUS_CURVE_CARPET,
    FRACTUS_CURVE_DRAGON,
    FRACTUS_CURVE_PEANO,
    FRACTUS_CURVE_HILBERT,
    FRACTUS_CURVE_HILBERT_3D,
    FRACTUS_CURVE_GOSPER,
    FRACTUS_CURVE_LEVY,
    FRACTUS_CURVE_COUNT
} fractus_curve_kind;


typedef fractus_status (*fractus_curve_renderer)(fractus_framebuffer *, const fractus_curve_params *,
    const fractus_render_progress *, fractus_attractor_window *);

typedef struct fractus_curve_drawing {
    fractus_curve_renderer render;
    fractus_graphic_kind kind;
} fractus_curve_drawing;

extern const fractus_curve_drawing fractus_curve_drawings[FRACTUS_CURVE_COUNT];

typedef struct fractus_curve_dialog {
    fractus_curve_kind model;
    fractus_curve_params saved[FRACTUS_CURVE_COUNT], draft;
    fractus_ui_numeric_field fields[5];
    fractus_attractor_panel panel;
    int dragging, error;
    fractus_point_i32 origin;
    double start[3];
} fractus_curve_dialog;

fractus_status fractus_app_curves(fractus_curve_dialog *dialog, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view);

#endif
