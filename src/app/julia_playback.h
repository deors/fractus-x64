#ifndef FRACTUS_APP_JULIA_PLAYBACK_H
#define FRACTUS_APP_JULIA_PLAYBACK_H

#include "app/state.h"

#define FRACTUS_JULIA_FPS 30u

uint64_t fractus_julia_cache_limit(uint64_t total, uint64_t available);
uint64_t fractus_julia_cache_budget(void);
uint64_t fractus_julia_frame_bytes(fractus_size_u32 size);

int fractus_app_restore_julia_frame(fractus_app_state *state);
void fractus_app_cache_julia_frame(fractus_app_state *state);

void fractus_app_start_julia_playback(fractus_app_state *state);
void fractus_app_update_julia_playback(fractus_app_state *state);
void fractus_app_record_julia_frame(fractus_app_state *state);
void fractus_app_stop_julia_playback(fractus_app_state *state, fractus_app_view previous);

#endif
