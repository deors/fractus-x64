#ifndef FRACTUS_X64_FORMATS_H
#define FRACTUS_X64_FORMATS_H

#include "base/framebuffer.h"
#include "core/julia_animation.h"
#include "core/curves.h"
#include "core/mountains.h"
#include "core/honda.h"
#include "core/ferns.h"
#include "core/newton.h"
#include "platform/graphics.h"
#include "platform/platform.h"
#include "base/types.h"

#define FRACTUS_DRAWING_VIDEO_MODE_COUNT 11u
#define FRACTUS_DRSG_HEADER_WORD_COUNT 121u

/* fractus.cfg: magic "FX64", uint16 version, uint16 header_size, then records.
   header_size counts from the first byte. Bytes past the 8-byte header are skipped.
   Each record is uint16 id, uint32 payload size, payload. Unknown ids are skipped.
   A foreign, short, or mismatched version is rejected whole. */
#define FRACTUS_CONFIG_MAGIC_0 ((uint8_t)'F')
#define FRACTUS_CONFIG_MAGIC_1 ((uint8_t)'X')
#define FRACTUS_CONFIG_MAGIC_2 ((uint8_t)'6')
#define FRACTUS_CONFIG_MAGIC_3 ((uint8_t)'4')
#define FRACTUS_CONFIG_VERSION 1u
#define FRACTUS_CONFIG_HEADER_SIZE 8u
#define FRACTUS_CONFIG_PALETTE_BYTES (FRACTUS_PALETTE_SPAN * 3u)

typedef enum fractus_config_record_id {
    FRACTUS_CONFIG_RECORD_DRAWING_VIDEO_MODE = 1,
    FRACTUS_CONFIG_RECORD_GRAPHIC_OUTPUT_FORMAT,
    FRACTUS_CONFIG_RECORD_ITERATIONS,
    FRACTUS_CONFIG_RECORD_ESCAPE_RADIUS_SQUARED,
    FRACTUS_CONFIG_RECORD_BIOMORPH_ITERATIONS,
    FRACTUS_CONFIG_RECORD_BIOMORPH_ESCAPE_RADIUS_SQUARED,
    FRACTUS_CONFIG_RECORD_BIOMORPH_CUTOFF,
    FRACTUS_CONFIG_RECORD_PLASMA_RECTANGULAR_SEED,
    FRACTUS_CONFIG_RECORD_PLASMA_RECTANGULAR_DISPERSION,
    FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_SEED,
    FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_GRAIN,
    FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_SEED,
    FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_COUNT,
    FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_RADIUS,
    FRACTUS_CONFIG_RECORD_PALETTE,
    FRACTUS_CONFIG_RECORD_DEFAULT_PALETTE,
    FRACTUS_CONFIG_RECORD_JULIA_LINEAR,
    FRACTUS_CONFIG_RECORD_JULIA_CIRCULAR,
    FRACTUS_CONFIG_RECORD_JULIA_ELLIPTICAL
} fractus_config_record_id;

typedef enum fractus_graphic_output_format {
    FRACTUS_GRAPHIC_OUTPUT_DRSG,
    FRACTUS_GRAPHIC_OUTPUT_PNG,
    FRACTUS_GRAPHIC_OUTPUT_BMP
} fractus_graphic_output_format;

typedef enum fractus_drawing_video_mode {
    FRACTUS_DRAWING_VIDEO_MODE_WINDOW_640X480 = 0,
    FRACTUS_DRAWING_VIDEO_MODE_WINDOW_800X600,
    FRACTUS_DRAWING_VIDEO_MODE_WINDOW_1024X768,
    FRACTUS_DRAWING_VIDEO_MODE_WINDOW_1280X960,
    FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1280X720,
    FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1920X1080,
    FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2560X1440,
    FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_3840X2160,
    FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1440X900,
    FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_1920X1200,
    FRACTUS_DRAWING_VIDEO_MODE_FULLSCREEN_2880X1800
} fractus_drawing_video_mode;

typedef struct fractus_config {
    fractus_julia_animation julia_animations[FRACTUS_JULIA_PATH_COUNT];
    uint8_t drawing_video_mode;
    uint8_t graphic_output_format;
    int16_t iterations;
    int16_t escape_radius_squared;
    int16_t biomorph_iterations;
    int16_t biomorph_escape_radius_squared;
    int16_t biomorph_cutoff;
    uint32_t plasma_rectangular_seed;
    int16_t plasma_rectangular_dispersion;
    uint32_t plasma_fractint_seed;
    int16_t plasma_fractint_grain;
    uint32_t plasma_circular_seed;
    int16_t plasma_circular_count;
    int16_t plasma_circular_radius;
    fractus_color_rgba8 palette[FRACTUS_PALETTE_SPAN];
    fractus_color_rgba8 default_palette[FRACTUS_PALETTE_SPAN];
} fractus_config;

uint8_t fractus_graphic_output_format_normalize(uint8_t format);
const char *fractus_graphic_output_extension(uint8_t format);

fractus_status fractus_config_init_default(fractus_config *config);
const fractus_color_rgba8 *fractus_default_palette(void);
fractus_status fractus_config_load(
    const char *path,
    fractus_config *config);
fractus_status fractus_config_save(
    const char *path,
    const fractus_config *config);

fractus_status fractus_drsp_load(
    const char *path,
    fractus_palette *palette);
fractus_status fractus_drsp_save(
    const char *path,
    const fractus_palette *palette);

fractus_status fractus_drsg_load(
    const char *path,
    fractus_indexed_image *image,
    fractus_palette *palette,
    uint16_t *video_mode);
fractus_status fractus_drsg_save(
    const char *path,
    const fractus_indexed_image *image,
    const fractus_palette *palette);
fractus_status fractus_bmp_save(
    const char *path,
    const fractus_indexed_image *image,
    const fractus_palette *palette);
fractus_status fractus_indexed_graphic_load(
    const char *path,
    fractus_indexed_image *image,
    fractus_palette *palette,
    uint16_t *video_mode);
fractus_status fractus_indexed_graphic_save(
    const char *path,
    const fractus_indexed_image *image,
    const fractus_palette *palette,
    uint8_t format);

int fractus_formats_file_exists(const char *path);
int fractus_formats_directory_exists(const char *path);
char fractus_formats_ascii_lower(char value);
int fractus_formats_has_extension(const char *name, const char *extension);
fractus_status fractus_formats_copy_path(
    const char *source,
    char *destination,
    size_t destination_size);
fractus_status fractus_formats_join_directory_path(
    const char *directory,
    const char *file_name,
    char separator,
    char *buffer,
    size_t buffer_size);
fractus_status fractus_formats_join_search_path(
    const char *prefix,
    const char *relative_path,
    char *buffer,
    size_t buffer_size);
fractus_status fractus_formats_get_parent_relative_path(
    const char *relative_path,
    char *buffer,
    size_t buffer_size);
fractus_status fractus_formats_resolve_path(
    const fractus_platform_context *platform,
    const char *relative_path,
    char *buffer,
    size_t buffer_size);
fractus_status fractus_formats_resolve_directory(
    const fractus_platform_context *platform,
    const char *relative_path,
    char *buffer,
    size_t buffer_size);
fractus_status fractus_formats_resolve_write_path(
    const fractus_platform_context *platform,
    const char *relative_path,
    char *buffer,
    size_t buffer_size);

#include "core/attractors.h"
#include "core/biomorphs.h"
#include "core/julia.h"
#include "core/mandelbrot.h"
#include "core/plasma.h"

typedef enum fractus_graphic_kind {
    FRACTUS_GRAPHIC_KIND_UNKNOWN = 0,
    FRACTUS_GRAPHIC_KIND_MANDELBROT,
    FRACTUS_GRAPHIC_KIND_MANDELBROT_DEM,
    FRACTUS_GRAPHIC_KIND_JULIA,
    FRACTUS_GRAPHIC_KIND_JULIA_DEM,
    FRACTUS_GRAPHIC_KIND_BIOMORPH,
    FRACTUS_GRAPHIC_KIND_PLASMA_RECTANGULAR,
    FRACTUS_GRAPHIC_KIND_PLASMA_CIRCULAR,
    FRACTUS_GRAPHIC_KIND_LORENZ,
    FRACTUS_GRAPHIC_KIND_PLASMA_FRACTINT,
    FRACTUS_GRAPHIC_KIND_HENON,
    FRACTUS_GRAPHIC_KIND_ROSSLER,
    FRACTUS_GRAPHIC_KIND_IKEDA,
    FRACTUS_GRAPHIC_KIND_GUMOWSKI_MIRA,
    FRACTUS_GRAPHIC_KIND_AIZAWA,
    FRACTUS_GRAPHIC_KIND_PETER_DE_JONG,
    FRACTUS_GRAPHIC_KIND_PICKOVER,
    FRACTUS_GRAPHIC_KIND_TINKERBELL,
    FRACTUS_GRAPHIC_KIND_THOMAS,
    FRACTUS_GRAPHIC_KIND_SVENSSON,
    FRACTUS_GRAPHIC_KIND_LOZI,
    FRACTUS_GRAPHIC_KIND_HALVORSEN,
    FRACTUS_GRAPHIC_KIND_CHUA,
    FRACTUS_GRAPHIC_KIND_DUFFING,
    FRACTUS_GRAPHIC_KIND_DUFFING_3D,
    FRACTUS_GRAPHIC_KIND_CHEN,
    FRACTUS_GRAPHIC_KIND_DADRAS,
    FRACTUS_GRAPHIC_KIND_SPROTT_F,
    FRACTUS_GRAPHIC_KIND_FIELD_GOLUBITSKY,
    FRACTUS_GRAPHIC_KIND_KOCH,
    FRACTUS_GRAPHIC_KIND_SIERPINSKI_TRIANGLE,
    FRACTUS_GRAPHIC_KIND_SIERPINSKI_CARPET,
    FRACTUS_GRAPHIC_KIND_HEIGHWAY_DRAGON,
    FRACTUS_GRAPHIC_KIND_PEANO,
    FRACTUS_GRAPHIC_KIND_HILBERT_2D,
    FRACTUS_GRAPHIC_KIND_HILBERT_3D,
    FRACTUS_GRAPHIC_KIND_GOSPER,
    FRACTUS_GRAPHIC_KIND_LEVY_C,
    FRACTUS_GRAPHIC_KIND_MOUNTAINS,
    FRACTUS_GRAPHIC_KIND_HONDA,
    FRACTUS_GRAPHIC_KIND_FERN,
    FRACTUS_GRAPHIC_KIND_NEWTON
} fractus_graphic_kind;

typedef struct fractus_graphic_metadata {
    fractus_graphic_kind kind;
    uint32_t width;
    uint32_t height;
    union {
        fractus_mandelbrot_params mandelbrot;
        fractus_mandelbrot_dem_params mandelbrot_dem;
        fractus_julia_params julia;
        fractus_julia_dem_params julia_dem;
        fractus_biomorph_params biomorph;
        fractus_plasma_params plasma_rectangular;
        fractus_plasma_circular_params plasma_circular;
        fractus_curve_params curve;
        fractus_mountain_params mountains;
        fractus_honda_params honda;
        fractus_fern_params fern;
        fractus_newton_params newton;
        fractus_attractor_2d_params map;
        fractus_attractor_3d_params flow;
        fractus_plasma_params plasma_fractint;
    } params;
} fractus_graphic_metadata;

fractus_graphic_metadata fractus_graphic_metadata_from_mandelbrot(
    const fractus_mandelbrot_params *params,
    uint32_t width,
    uint32_t height);
fractus_graphic_metadata fractus_graphic_metadata_from_mandelbrot_dem(
    const fractus_mandelbrot_dem_params *params,
    uint32_t width,
    uint32_t height);
fractus_graphic_metadata fractus_graphic_metadata_from_julia(
    const fractus_julia_params *params,
    uint32_t width,
    uint32_t height);
fractus_graphic_metadata fractus_graphic_metadata_from_julia_dem(
    const fractus_julia_dem_params *params,
    uint32_t width,
    uint32_t height);
fractus_graphic_metadata fractus_graphic_metadata_from_biomorph(
    const fractus_biomorph_params *params,
    uint32_t width,
    uint32_t height);
fractus_graphic_metadata fractus_graphic_metadata_from_plasma_rectangular(
    const fractus_plasma_params *params,
    uint32_t width,
    uint32_t height);
fractus_graphic_metadata fractus_graphic_metadata_from_plasma_circular(
    const fractus_plasma_circular_params *params,
    uint32_t width,
    uint32_t height);
fractus_graphic_metadata fractus_graphic_metadata_from_plasma_fractint(
    const fractus_plasma_params *params,
    uint32_t width,
    uint32_t height);
fractus_graphic_metadata fractus_graphic_metadata_from_map(
    const fractus_attractor_2d_params *params,
    uint32_t width,
    uint32_t height);

fractus_graphic_metadata fractus_graphic_metadata_from_flow(
    const fractus_attractor_3d_params *params,
    uint32_t width,
    uint32_t height);

typedef struct fractus_video_metadata {
    fractus_graphic_metadata drawing;
    fractus_julia_path path;
    fractus_julia_animation settings;
    uint32_t fps;
    uint32_t frames;
} fractus_video_metadata;

fractus_status fractus_video_metadata_save_json(const char *path, const fractus_video_metadata *video);

fractus_status fractus_graphic_metadata_save_json(
    const char *path,
    const fractus_graphic_metadata *metadata);
fractus_status fractus_graphic_metadata_load_json(
    const char *path,
    fractus_graphic_metadata *metadata);

#endif
