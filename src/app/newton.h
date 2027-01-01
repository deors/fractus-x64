#ifndef FRACTUS_APP_NEWTON_H
#define FRACTUS_APP_NEWTON_H
#include "app/commons.h"
#include "core/newton.h"

enum { NEWTON_DEGREE, NEWTON_REAL, NEWTON_IMAG, NEWTON_C_REAL, NEWTON_C_IMAG, NEWTON_LIMIT, NEWTON_PRECISION, NEWTON_RADIUS,
       NEWTON_XMIN, NEWTON_XMAX, NEWTON_YMIN, NEWTON_YMAX, NEWTON_FIELDS };
extern const char *const fractus_newton_modes[NEWTON_MODES];
typedef struct fractus_newton_dialog {
    fractus_newton_params saved[NEWTON_MODELS];
    fractus_ui_numeric_field fields[NEWTON_FIELDS];
    int model, mode, error;
} fractus_newton_dialog;

void fractus_newton_format_equation(char *text, size_t size, const fractus_newton_params *p);
fractus_status fractus_app_newton(fractus_newton_dialog *d, fractus_framebuffer *fb,
    const fractus_font_library *fonts, fractus_ui_context *ui, fractus_app_view *view, fractus_size_u32 size);
#endif
