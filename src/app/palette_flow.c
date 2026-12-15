#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "app/fractal.h"

#include <stdio.h>
#include <string.h>
#include "app/palette_flow.h"

int fractus_app_key_is_palette_faster(uint32_t key)
{
    return key == (uint32_t)'+' || key == (uint32_t)FRACTUS_PLATFORM_KEY_KP_PLUS;
}

int fractus_app_key_is_palette_slower(uint32_t key)
{
    return key == (uint32_t)'-' || key == (uint32_t)FRACTUS_PLATFORM_KEY_KP_MINUS;
}

int fractus_app_key_adjusts_palette_flow(uint32_t key)
{
    return fractus_app_key_is_palette_faster(key) ||
        fractus_app_key_is_palette_slower(key) ||
        key == (uint32_t)FRACTUS_PLATFORM_KEY_BACKSPACE;
}

void fractus_app_install_ui_system_palette(fractus_framebuffer *ui)
{
    if (ui != NULL && ui->initialized) {
        (void)fractus_palette_install_system(&ui->palette);
        ui->palette_dirty = 1;
    }
}

void fractus_app_restore_active_palette(
    fractus_framebuffer *drawing,
    fractus_framebuffer *ui,
    const fractus_config *config)
{
    (void)fractus_app_apply_config(drawing, config);
    fractus_app_install_ui_system_palette(ui);
}

void fractus_app_clear_palette_flow(
    int *active,
    int *rate,
    int *forward,
    uint32_t *wait_frames)
{
    *active = 0;
    *rate = 0;
    *forward = 1;
    *wait_frames = 0u;
}

void fractus_app_step_palette_flow(
    fractus_framebuffer *framebuffer,
    int rate,
    int forward,
    uint32_t *wait_frames)
{
    int direction = forward ? 1 : -1;
    int steps = 1;
    int i;

    if (rate > FRACTUS_APP_PALETTE_FLOW_RATE_MAX) {
        rate = FRACTUS_APP_PALETTE_FLOW_RATE_MAX;
    } else if (rate < FRACTUS_APP_PALETTE_FLOW_RATE_MIN) {
        rate = FRACTUS_APP_PALETTE_FLOW_RATE_MIN;
    }

    if (rate > 0) {
        steps = 1 << rate;
        *wait_frames = 0u;
    } else if (rate < 0) {
        uint32_t period = 1u << (uint32_t)(-rate);

        *wait_frames += 1u;
        if (*wait_frames < period) {
            return;
        }
        *wait_frames = 0u;
    } else {
        *wait_frames = 0u;
    }

    for (i = 0; i < steps; ++i) {
        (void)fractus_framebuffer_cycle_palette(
            framebuffer,
            FRACTUS_PALETTE_OFFSET,
            FRACTUS_PALETTE_SPAN,
            direction);
    }
}
