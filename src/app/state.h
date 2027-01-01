#ifndef FRACTUS_APP_STATE_H
#define FRACTUS_APP_STATE_H

#include "app/buffers.h"
#include "app/curves.h"
#include "app/mountains.h"
#include "app/honda.h"
#include "app/ferns.h"
#include "app/newton.h"
#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "io/formats.h"
#include "app/fractal.h"

typedef struct fractus_julia_playback {
    fractus_julia_path path;
    fractus_julia_animation settings;
    int active;
    int paused;
    int finished;
    uint32_t frame;
    struct fractus_julia_cached_frame **cache;
    uint32_t cache_capacity;
    fractus_size_u32 cache_size;
    struct fractus_video *video;
    uint32_t recorded;
    uint32_t recorded_from_cache;
    int frame_from_cache;
    int start_video;
    fractus_graphic_metadata video_drawing;
    char video_path[512];
    char video_message[128];
    uint64_t message_until;
} fractus_julia_playback;

typedef struct fractus_app_state {
    fractus_julia_playback playback;
    fractus_app_buffers core;
    fractus_ui_context ui;
    fractus_platform_context platform;
    fractus_platform_event event;
    fractus_platform_surface surface;
    fractus_framebuffer *present_framebuffer;
    fractus_framebuffer zone_overlay_framebuffer;
    fractus_app_graphic_file graphic_files[FRACTUS_APP_GRAPHIC_FILE_CAPACITY];
    fractus_app_palette_file palette_files[FRACTUS_APP_PALETTE_FILE_CAPACITY];
    fractus_font_library fonts;
    fractus_config config;
    fractus_config config_draft;
    fractus_app_view animation_return_view;
    fractus_julia_path animation_page;
    fractus_ui_numeric_field animation_fields[5];
    uint64_t animation_budget;
    uint64_t animation_budget_refresh;
    fractus_mandelbrot_params mandelbrot_params;
    fractus_mandelbrot_params mandelbrot_pending;
    fractus_mandelbrot_dem_params mandelbrot_dem_params;
    fractus_mandelbrot_dem_params mandelbrot_dem_pending;
    fractus_julia_params julia_params;
    fractus_julia_params julia_pending;
    fractus_julia_dem_params julia_dem_params;
    fractus_julia_dem_params julia_dem_pending;
    fractus_biomorph_params biomorph_params;
    fractus_biomorph_params biomorph_pending;
    fractus_plasma_params plasma_rectangular_params;
    fractus_plasma_params plasma_rectangular_pending;
    fractus_plasma_params plasma_fractint_params;
    fractus_plasma_params plasma_fractint_pending;
    fractus_plasma_circular_params plasma_circular_params;
    fractus_plasma_circular_params plasma_circular_pending;
    fractus_app_zone_selection zone_selection;
    fractus_app_zoom_history zoom_history;
    int plane_drag_active;
    int plane_drag_moved;
    fractus_app_view plane_drag_view;
    fractus_point_i32 plane_drag_pixel;
    fractus_color_rgba8 palette_original_color;
    fractus_color_rgba8 palette_pending_color;
    fractus_color_rgba8 palette_copy_color;
    fractus_ui_numeric_field iterations_field;
    fractus_ui_numeric_field escape_radius_field;
    fractus_ui_numeric_field biomorph_iterations_field;
    fractus_ui_numeric_field biomorph_radius_field;
    fractus_ui_numeric_field biomorph_cutoff_field;
    fractus_ui_numeric_field plasma_rect_seed_field;
    fractus_ui_numeric_field plasma_fractint_seed_field;
    fractus_ui_numeric_field plasma_fractint_grain_field;
    fractus_ui_numeric_field plasma_circ_seed_field;
    fractus_ui_numeric_field plasma_rect_dispersion_field;
    fractus_ui_numeric_field plasma_circ_count_field;
    fractus_ui_numeric_field plasma_circ_radius_field;
    fractus_ui_numeric_field palette_red_field;
    fractus_ui_numeric_field palette_green_field;
    fractus_ui_numeric_field palette_blue_field;
    fractus_app_mandelbrot_fields mandelbrot_fields;
    fractus_app_mandelbrot_fields mandelbrot_dem_fields;
    fractus_app_julia_fields julia_fields;
    fractus_app_julia_fields julia_dem_fields;
    fractus_app_biomorph_fields biomorph_fields;
    fractus_app_plasma_fields plasma_fields;
    fractus_app_view view;
    char font_path[512];
    char cfg_path[512];
    char runtime_error_message[160];
    char selected_graphic_path[512];
    char last_saved_filename[64];
    int running;
    int config_notice;
    int has_event;
    int save_next_graphic;
    int swallow_escape;
    int drawing_presented_once;
    int mandelbrot_needs_render;
    int mandelbrot_dem_needs_render;
    int julia_needs_render;
    int julia_dem_needs_render;
    int biomorph_needs_render;
    int plasma_rectangular_needs_render;
    int plasma_fractint_needs_render;
    int plasma_circular_needs_render;
    int attractor_needs_render;
    int palette_flow_active;
    int palette_flow_rate;
    int palette_flow_forward;
    uint32_t palette_flow_wait;
    int drawing_hud_visible;
    int has_render_time;
    uint32_t last_render_ms;
    double frame_fps;
    uint64_t previous_frame_ms;
    uint64_t render_started_ms;
    int present_is_drawing;
    fractus_attractor_2d_params henon_params;
    fractus_attractor_2d_params ikeda_params;
    fractus_attractor_2d_params gumowski_params;
    fractus_attractor_2d_params dejong_params;
    fractus_attractor_2d_params lozi_params;
    fractus_attractor_2d_params duffing_params;
    fractus_attractor_2d_params field_golubitsky_params;
    fractus_attractor_2d_params svensson_params;
    fractus_attractor_2d_params pickover_params;
    fractus_attractor_2d_params tinkerbell_params;
    fractus_attractor_window attractor_visible;
    int attractor_panning, attractor_pan_moved;
    fractus_point_i32 attractor_pan_start, attractor_pan_end;
    fractus_flow_cache flow_cache;
    int flow_animating;
    int map_animating;
    int phase_animating;
    double duffing_phase;
    uint64_t phase_last_ms;
    fractus_duffing_cache *duffing_cache;
    fractus_map_trail *map_trail;
    int trail_palette_saved;
    fractus_palette trail_palette;
    fractus_attractor_3d_params flow_camera;
    int flow_dragging;
    fractus_point_i32 flow_pointer;
    fractus_attractor_3d_params lorenz_params;
    fractus_attractor_3d_params flow_pending;
    fractus_attractor_3d_params dadras_params;
    fractus_attractor_3d_params chen_params;
    fractus_attractor_3d_params rossler_params;
    fractus_attractor_3d_params aizawa_params;
    fractus_attractor_3d_params duffing_3d_params;
    fractus_attractor_3d_params chua_params;
    fractus_attractor_3d_params sprott_f_params;
    fractus_attractor_3d_params halvorsen_params;
    fractus_attractor_3d_params thomas_params;
    fractus_curve_dialog curves;
    fractus_mountain_dialog mountains;
    fractus_honda_dialog honda;
    fractus_newton_dialog newton;
    fractus_fern_dialog ferns;
    fractus_app_attractor_fields attractor_fields;
    fractus_app_attractor_method attractor_selected_method;
    fractus_graphic_metadata loaded_graphic_metadata;
    int has_loaded_graphic_metadata;
    int graphic_metadata_panel_visible;
    int drawing_footer_visible;
    uint32_t save_feedback_frames;
    uint32_t palette_selected_index;
    uint32_t palette_copy_source_index;
    uint32_t palette_gradient_first_index;
    size_t graphic_file_count;
    size_t graphic_file_page;
    size_t palette_file_count;
    size_t palette_file_page;
} fractus_app_state;

static inline fractus_attractor_3d_params *fractus_active_flow(fractus_app_state *state)
{
    switch (state->attractor_selected_method) {
    case FRACTUS_APP_ATTRACTOR_METHOD_DADRAS: return &state->dadras_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_CHEN: return &state->chen_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_ROSSLER: return &state->rossler_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_DUFFING_3D: return &state->duffing_3d_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_CHUA: return &state->chua_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_SPROTT_F: return &state->sprott_f_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_HALVORSEN: return &state->halvorsen_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_THOMAS: return &state->thomas_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_AIZAWA: return &state->aizawa_params;
    default: return &state->lorenz_params;
    }
}

static inline fractus_attractor_2d_params *fractus_active_map(fractus_app_state *state)
{
    switch (state->attractor_selected_method) {
    case FRACTUS_APP_ATTRACTOR_METHOD_TINKERBELL: return &state->tinkerbell_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_LOZI: return &state->lozi_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_DUFFING: return &state->duffing_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_FIELD_GOLUBITSKY: return &state->field_golubitsky_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_SVENSSON: return &state->svensson_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_PICKOVER: return &state->pickover_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_PETER_DE_JONG: return &state->dejong_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_GUMOWSKI_MIRA: return &state->gumowski_params;
    case FRACTUS_APP_ATTRACTOR_METHOD_IKEDA: return &state->ikeda_params;
    default: return &state->henon_params;
    }
}

typedef struct fractus_drawing_frame {
    int save_requested_this_frame;
    int render_save_next_graphic;
    int render_aborted;
} fractus_drawing_frame;

#endif
