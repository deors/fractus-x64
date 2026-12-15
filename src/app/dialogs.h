#ifndef FRACTUS_APP_DIALOGS_H
#define FRACTUS_APP_DIALOGS_H

#include "app/app.h"

fractus_status fractus_app_run_error_view(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    char *error_message,
    fractus_app_view *view);

fractus_status fractus_app_run_config_format_notice_view(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_app_view *view);

fractus_status fractus_app_run_about_view(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_app_view *view);

#endif
