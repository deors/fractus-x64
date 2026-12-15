#ifndef FRACTUS_X64_APP_FILES_H
#define FRACTUS_X64_APP_FILES_H

#include "app/app.h"
#include "app/commons.h"

fractus_status fractus_app_load_palette_into_state(
    const char *palette_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path);

fractus_status fractus_app_load_graphic_palette_into_state(
    const char *graphic_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path);

fractus_status fractus_app_restore_default_palette(
    const fractus_platform_context *platform,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path);

fractus_status fractus_app_save_current_palette_file(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path);

fractus_status fractus_app_load_graphic_into_state(
    const char *graphic_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path);

fractus_status fractus_app_load_graphic_into_state_ex(
    const char *graphic_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path,
    fractus_graphic_metadata *out_metadata,
    int *out_has_metadata);

fractus_status fractus_app_change_graphic_palette_into_state(
    const fractus_platform_context *platform,
    const char *graphic_path,
    const char *palette_path,
    fractus_framebuffer *framebuffer,
    fractus_config *config,
    const char *cfg_path);

fractus_status fractus_app_save_current_graphic_file_ex(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    const fractus_graphic_metadata *metadata,
    char *out_saved_name,
    size_t out_saved_name_size,
    uint8_t graphic_output_format);

fractus_status fractus_app_save_next_graphic_if_requested_ex(
    const fractus_platform_context *platform,
    const fractus_framebuffer *framebuffer,
    const fractus_graphic_metadata *metadata,
    int *save_next_graphic,
    char *error_message,
    size_t error_message_size,
    char *out_saved_name,
    size_t out_saved_name_size,
    uint8_t graphic_output_format);

#endif
