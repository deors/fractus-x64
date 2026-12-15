#ifndef FRACTUS_APP_PALETTE_EDITOR_H
#define FRACTUS_APP_PALETTE_EDITOR_H

#include "app/commons.h"

typedef enum fractus_app_palette_color_action {
    FRACTUS_APP_PALETTE_RED_DEC = 0,
    FRACTUS_APP_PALETTE_RED_INC,
    FRACTUS_APP_PALETTE_GREEN_DEC,
    FRACTUS_APP_PALETTE_GREEN_INC,
    FRACTUS_APP_PALETTE_BLUE_DEC,
    FRACTUS_APP_PALETTE_BLUE_INC,
    FRACTUS_APP_PALETTE_COLOR_ACCEPT,
    FRACTUS_APP_PALETTE_COLOR_CANCEL
} fractus_app_palette_color_action;

void fractus_app_arm_palette_swatches(const fractus_framebuffer *palette_framebuffer);

void fractus_app_arm_palette_preview(fractus_rect_i32 rect, fractus_color_rgba8 color);

void fractus_app_paint_palette_overlay(fractus_framebuffer *framebuffer);

void fractus_app_clear_palette_overlay(void);

fractus_status fractus_app_run_palette_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_app_view *view);

fractus_status fractus_app_run_palette_edit_select_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    uint32_t *palette_selected_index,
    fractus_color_rgba8 *palette_original_color,
    fractus_color_rgba8 *palette_pending_color,
    fractus_ui_numeric_field *red_field,
    fractus_ui_numeric_field *green_field,
    fractus_ui_numeric_field *blue_field,
    fractus_app_view *view);

fractus_status fractus_app_run_palette_edit_color_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const char *cfg_path,
    fractus_config *config,
    uint32_t palette_selected_index,
    fractus_color_rgba8 palette_original_color,
    fractus_color_rgba8 *palette_pending_color,
    fractus_ui_numeric_field *red_field,
    fractus_ui_numeric_field *green_field,
    fractus_ui_numeric_field *blue_field,
    fractus_app_view *view);

fractus_status fractus_app_run_palette_copy_source_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    fractus_color_rgba8 *palette_copy_color,
    uint32_t *palette_copy_source_index,
    fractus_app_view *view);

fractus_status fractus_app_run_palette_copy_targets_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const char *cfg_path,
    fractus_config *config,
    uint32_t palette_copy_source_index,
    fractus_color_rgba8 palette_copy_color,
    fractus_app_view *view);

fractus_status fractus_app_run_palette_gradient_first_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    uint32_t *palette_gradient_first_index,
    fractus_app_view *view);

fractus_status fractus_app_run_palette_gradient_second_view(
    fractus_framebuffer *framebuffer,
    fractus_framebuffer *palette_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const char *cfg_path,
    fractus_config *config,
    uint32_t palette_gradient_first_index,
    fractus_app_view *view);

#endif
