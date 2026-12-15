#ifndef FRACTUS_APP_PALETTE_FLOW_H
#define FRACTUS_APP_PALETTE_FLOW_H

#include "app/app.h"

enum {
    FRACTUS_APP_PALETTE_FLOW_RATE_MIN = -6,
    FRACTUS_APP_PALETTE_FLOW_RATE_MAX = 6
};

int fractus_app_key_is_palette_faster(uint32_t key);

int fractus_app_key_is_palette_slower(uint32_t key);

int fractus_app_key_adjusts_palette_flow(uint32_t key);

void fractus_app_install_ui_system_palette(fractus_framebuffer *ui);

void fractus_app_restore_active_palette(
    fractus_framebuffer *drawing,
    fractus_framebuffer *ui,
    const fractus_config *config);

void fractus_app_clear_palette_flow(
    int *active,
    int *rate,
    int *forward,
    uint32_t *wait_frames);

void fractus_app_step_palette_flow(
    fractus_framebuffer *framebuffer,
    int rate,
    int forward,
    uint32_t *wait_frames);

#endif
