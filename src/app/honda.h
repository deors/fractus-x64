#ifndef FRACTUS_APP_HONDA_H
#define FRACTUS_APP_HONDA_H
#include "app/attractor_view.h"
#include "core/honda.h"

typedef struct fractus_honda_dialog {
    fractus_honda_params saved[HONDA_COUNT], draft;
    fractus_honda_cache cache;
    fractus_attractor_panel panel;
    fractus_ui_numeric_field fields[14];
    int count_level, count_seed, count_branching, count_termination;
    uint32_t segments;
    int dragging, error;
    int growing, cycling_seasons;
    uint64_t last_growth_ms;
    fractus_point_i32 origin;
    double start[3];
    double saved_angles[HONDA_COUNT][3];
} fractus_honda_dialog;

extern const char *const fractus_honda_names[HONDA_COUNT];
const char *fractus_honda_palette_name(int palette);
const char *fractus_honda_leaf_name(int shape);
fractus_status fractus_app_honda(fractus_honda_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view);
#endif
