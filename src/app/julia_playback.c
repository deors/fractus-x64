#include "app/julia_playback.h"
#include "app/display.h"
#include "platform/video.h"
#include <stdio.h>

#include <stdlib.h>
#include <string.h>

/* Allocate indexed frames on demand. A long cycle can still play beyond the cached prefix. */


typedef struct fractus_julia_cached_frame {
    fractus_app_view view;
    union {
        fractus_julia_params julia;
        fractus_julia_dem_params dem;
    } params;
    uint8_t pixels[];
} fractus_julia_cached_frame;

uint64_t fractus_julia_cache_limit(uint64_t total, uint64_t available)
{
    const uint64_t reserve = UINT64_C(512) * 1024 * 1024;
    if (available <= reserve) return 0;
    uint64_t limit = total / 8;
    if (limit > available / 2) limit = available / 2;
    if (limit > available - reserve) limit = available - reserve;
    return limit;
}

uint64_t fractus_julia_cache_budget(void)
{
    uint64_t total, available;
    fractus_platform_memory(&total, &available);
    return fractus_julia_cache_limit(total, available);
}

uint64_t fractus_julia_frame_bytes(fractus_size_u32 size)
{
    return (uint64_t)size.width * size.height + sizeof(fractus_julia_cached_frame) +
        sizeof(fractus_julia_cached_frame *);
}

static void clear_cache(fractus_julia_playback *p)
{
    if (p->cache) {
        for (uint32_t i = 0; i < p->cache_capacity; ++i) free(p->cache[i]);
        free(p->cache);
    }
    p->cache = NULL;
    p->cache_capacity = 0;
    p->cache_size = (fractus_size_u32){0};
}

static void copy_indices(uint8_t *dst, size_t dst_pitch, const uint8_t *src, size_t src_pitch,
    fractus_size_u32 size)
{
    for (uint32_t row = 0; row < size.height; ++row) {
        memcpy(dst + row * dst_pitch, src + row * src_pitch, size.width);
    }
}

int fractus_app_restore_julia_frame(fractus_app_state *state)
{
    fractus_julia_playback *p = &state->playback;
    fractus_framebuffer *fb = &state->core.drawing_framebuffer;
    p->frame_from_cache = 0;
    if (!p->active || (!p->settings.repeat && !p->start_video && !p->video)) return 0;
    if (fb->size.width != p->cache_size.width || fb->size.height != p->cache_size.height) {
        if (!p->settings.repeat) return 0;
        clear_cache(p);
        p->cache_size = fb->size;
        uint64_t capacity = fractus_julia_cache_budget() / fractus_julia_frame_bytes(fb->size);
        uint32_t count = (uint32_t)p->settings.seconds * FRACTUS_JULIA_FPS;
        p->cache_capacity = capacity < count ? (uint32_t)capacity : count;
        if (p->cache_capacity) p->cache = calloc(p->cache_capacity, sizeof(*p->cache));
    }
    if (!p->cache || p->frame >= p->cache_capacity) return 0;
    fractus_julia_cached_frame *entry = p->cache[p->frame];
    if (!entry || entry->view != state->view) return 0;

    /* Compare the complete render inputs, including the high-precision zoom window.
       The palette and UI overlays are applied separately at presentation time. */
    if (entry->view == FRACTUS_APP_VIEW_JULIA) {
        if (memcmp(&entry->params.julia, &state->julia_params, sizeof(state->julia_params))) return 0;
    } else if (memcmp(&entry->params.dem, &state->julia_dem_params, sizeof(state->julia_dem_params))) {
        return 0;
    }
    copy_indices(fb->index_pixels, fb->pitch_pixels, entry->pixels, fb->size.width, fb->size);
    fb->pixels_dirty = 1;
    p->frame_from_cache = 1;
    return 1;
}

void fractus_app_cache_julia_frame(fractus_app_state *state)
{
    fractus_julia_playback *p = &state->playback;
    const fractus_framebuffer *fb = &state->core.drawing_framebuffer;
    if (!p->active || !p->settings.repeat || !p->cache || p->frame >= p->cache_capacity ||
        fb->size.width != p->cache_size.width || fb->size.height != p->cache_size.height) return;
    fractus_julia_cached_frame *entry = p->cache[p->frame];
    if (!entry) {
        entry = malloc(sizeof(*entry) + (size_t)fb->size.width * fb->size.height);
        if (!entry) return;
        p->cache[p->frame] = entry;
    }
    entry->view = state->view;
    if (state->view == FRACTUS_APP_VIEW_JULIA) {
        memcpy(&entry->params.julia, &state->julia_params, sizeof(state->julia_params));
    } else {
        memcpy(&entry->params.dem, &state->julia_dem_params, sizeof(state->julia_dem_params));
    }
    copy_indices(entry->pixels, fb->size.width, fb->index_pixels, fb->pitch_pixels, fb->size);
}

void fractus_app_start_julia_playback(fractus_app_state *state)
{
    const fractus_julia_path path = state->animation_page;
    if ((unsigned)path >= FRACTUS_JULIA_PATH_COUNT) {
        return;
    }
    if (state->playback.video) fractus_video_close(state->playback.video, 0);
    clear_cache(&state->playback);
    state->playback = (fractus_julia_playback){
        .path = path, .settings = state->config_draft.julia_animations[path], .active = 1
    };
    if (state->animation_return_view == FRACTUS_APP_VIEW_JULIA_DEM_CONFIG) {
        state->julia_dem_params = state->julia_dem_pending;
        state->view = FRACTUS_APP_VIEW_JULIA_DEM;
    } else {
        state->julia_params = state->julia_pending;
        state->view = FRACTUS_APP_VIEW_JULIA;
    }
}

static void video_notice(fractus_app_state *state, const char *message)
{
    fractus_julia_playback *p = &state->playback;
    snprintf(p->video_message, sizeof(p->video_message), "%s", message);
    p->message_until = fractus_platform_get_ticks_ms(&state->platform) + 4000;
}

static void finish_video(fractus_app_state *state, int save)
{
    fractus_julia_playback *p = &state->playback;
    int ok = fractus_video_close(p->video, save);
    p->video = NULL;
    if (ok) {
        const char *name = strrchr(p->video_path, '/');
        char text[96];
        snprintf(text, sizeof(text), "MP4 guardado en dibujos/%.48s", name ? name + 1 : p->video_path);
        fractus_video_metadata metadata = {
            p->video_drawing, p->path, p->settings, FRACTUS_JULIA_FPS, p->recorded
        };
        char json[sizeof(p->video_path) + 2];
        snprintf(json, sizeof(json), "%.*s.json", (int)strlen(p->video_path) - 4, p->video_path);
        if (fractus_video_metadata_save_json(json, &metadata) != FRACTUS_STATUS_OK) {
            video_notice(state, "MP4 guardado, pero no se pudo guardar el JSON.");
        } else {
            video_notice(state, text);
        }
        fractus_app_log(p->video_path);
    } else {
        video_notice(state, "Error al grabar MP4. Revise FFmpeg y el espacio disponible.");
    }
}

void fractus_app_record_julia_frame(fractus_app_state *state)
{
    fractus_julia_playback *p = &state->playback;
    fractus_framebuffer *fb = &state->core.drawing_framebuffer;
    uint32_t count = (uint32_t)p->settings.seconds * FRACTUS_JULIA_FPS;
    if (p->start_video) {
        p->start_video = 0;
        p->recorded = 0;
        p->recorded_from_cache = 0;
        if (fractus_app_resolve_video_write_path(&state->platform,
                p->video_path, sizeof(p->video_path)) != FRACTUS_STATUS_OK) {
            video_notice(state, "No se puede guardar el MP4 en dibujos.");
        } else {
            p->video_drawing = state->view == FRACTUS_APP_VIEW_JULIA
                ? fractus_graphic_metadata_from_julia(&state->julia_params, fb->size.width, fb->size.height)
                : fractus_graphic_metadata_from_julia_dem(&state->julia_dem_params, fb->size.width, fb->size.height);
            p->video = fractus_video_open(p->video_path, fb->size, FRACTUS_JULIA_FPS);
            if (!p->video) video_notice(state, "No se pudo iniciar FFmpeg. Revise la instalación y la carpeta dibujos.");
        }
    }
    if (p->video && p->recorded == p->frame) {
        if (!fractus_video_frame(p->video, fb)) finish_video(state, 0);
        else {
            if (p->frame_from_cache) ++p->recorded_from_cache;
            if (++p->recorded == count) finish_video(state, 1);
        }
    }
    if (p->video) {
        snprintf(p->video_message, sizeof(p->video_message), "MP4 %u/%u   De memoria: %u   V para finalizar",
            (unsigned)p->recorded, (unsigned)count, (unsigned)p->recorded_from_cache);
    } else if (fractus_platform_get_ticks_ms(&state->platform) >= p->message_until) {
        return;
    }
    /* Always draw the indicator on a separate surface after encoding. */
    if (state->present_framebuffer == fb) {
        if (fractus_app_copy_framebuffer_for_overlay(&state->zone_overlay_framebuffer, fb) != FRACTUS_STATUS_OK) return;
        state->present_framebuffer = &state->zone_overlay_framebuffer;
    }
    fractus_framebuffer *overlay = state->present_framebuffer;
    int32_t w, h;
    int32_t scale = (int32_t)fractus_app_drawing_text_scale(overlay->size.height);
    if (fractus_font_measure_text(&state->fonts, FRACTUS_FONT_ARIAL, p->video_message, &w, &h) == FRACTUS_STATUS_OK &&
        fractus_framebuffer_begin_chrome(overlay) == FRACTUS_STATUS_OK) {
        while (scale > 1 && (w + 28) * scale > (int32_t)overlay->size.width) --scale;
        (void)fractus_graphics_fill_rect(overlay,
            (fractus_rect_i32){8 * scale, 8 * scale, (w + 12) * scale, (h + 8) * scale}, 0u);
        (void)fractus_font_draw_text_scaled(overlay, &state->fonts, FRACTUS_FONT_ARIAL,
            14 * scale, 12 * scale, 15u, p->video_message, (uint32_t)scale);
    }
}

void fractus_app_update_julia_playback(fractus_app_state *state)
{
    fractus_julia_playback *p = &state->playback;
    const fractus_julia_animation *a = &p->settings;
    uint32_t count = (uint32_t)a->seconds * FRACTUS_JULIA_FPS;
    if (count < 2u || (state->view != FRACTUS_APP_VIEW_JULIA && state->view != FRACTUS_APP_VIEW_JULIA_DEM)) {
        return;
    }
    if (state->ui.key_press_pending && !state->ui.key_press_repeat &&
        (state->ui.key_pressed == 'v' || state->ui.key_pressed == 'V')) {
        if (p->video) {
            finish_video(state, 1);
        } else {
            p->start_video = 1;
            p->frame = 0;
            p->paused = p->finished = 0;
            state->drawing_presented_once = 0;
        }
    }
    if (state->ui.key_press_pending && !state->ui.key_press_repeat && state->ui.key_pressed == ' ') {
        p->paused = !p->paused;
    }
    if (state->drawing_presented_once) {
        if (p->paused || p->finished) {
            return;
        }
        p->frame = (p->frame + 1u) % count;
    }
    p->finished = !a->repeat && p->frame + 1u == count;
    double real, imag;
    if (fractus_julia_sample_path(p->path, a, p->frame, count, &real, &imag) != FRACTUS_STATUS_OK) {
        return;
    }
    if (state->view == FRACTUS_APP_VIEW_JULIA) {
        state->julia_params.constant_real = real;
        state->julia_params.constant_imag = imag;
        state->julia_needs_render = 1;
    } else {
        state->julia_dem_params.constant_real = real;
        state->julia_dem_params.constant_imag = imag;
        state->julia_dem_needs_render = 1;
    }
}

void fractus_app_stop_julia_playback(fractus_app_state *state, fractus_app_view previous)
{
    if (previous == FRACTUS_APP_VIEW_JULIA) {
        state->julia_params.constant_real = state->julia_pending.constant_real;
        state->julia_params.constant_imag = state->julia_pending.constant_imag;
    } else {
        state->julia_dem_params.constant_real = state->julia_dem_pending.constant_real;
        state->julia_dem_params.constant_imag = state->julia_dem_pending.constant_imag;
    }
    if (state->playback.video) fractus_video_close(state->playback.video, 0);
    clear_cache(&state->playback);
    state->playback = (fractus_julia_playback){0};
}
