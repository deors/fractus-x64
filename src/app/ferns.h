#ifndef FRACTUS_APP_FERNS_H
#define FRACTUS_APP_FERNS_H
#include "app/attractor_view.h"
#include "core/ferns.h"

typedef struct fractus_fern_dialog {
    fractus_fern_params saved[FERN_COUNT], draft;
    fractus_ui_numeric_field fields[4];
    fractus_attractor_panel panel;
    int error;
} fractus_fern_dialog;

extern const char *const fractus_fern_names[FERN_COUNT];
extern const char *const fractus_fern_palettes[FERN_PALETTES];
fractus_status fractus_app_ferns(fractus_fern_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view);
#endif
