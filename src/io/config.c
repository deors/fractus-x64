#include "io/formats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "io/binary.h"

static uint8_t fractus_valid_drawing_video_mode(uint8_t value)
{
    return (value < FRACTUS_DRAWING_VIDEO_MODE_COUNT) ? value : (uint8_t)FRACTUS_DRAWING_VIDEO_MODE_WINDOW_640X480;
}

static const fractus_color_rgba8 fractus_default_fractal_palette[FRACTUS_PALETTE_SPAN] = {
    {121,  61, 121, 255u}, {117,  61, 121, 255u}, {117,  65, 130, 255u}, {117,  69, 134, 255u},
    {113,  69, 138, 255u}, {113,  73, 142, 255u}, {113,  77, 142, 255u}, {109,  77, 146, 255u},
    {109,  81, 150, 255u}, {109,  85, 154, 255u}, {105,  85, 158, 255u}, {105,  85, 158, 255u},
    {105,  89, 162, 255u}, {101,  89, 166, 255u}, {101,  93, 170, 255u}, {101,  97, 170, 255u},
    { 98,  95, 172, 255u}, { 96,  93, 174, 255u}, { 94,  91, 176, 255u}, { 92,  89, 178, 255u},
    { 90,  87, 180, 255u}, { 88,  85, 182, 255u}, { 86,  83, 185, 255u}, { 84,  81, 187, 255u},
    { 82,  79, 189, 255u}, { 80,  77, 191, 255u}, { 78,  76, 193, 255u}, { 76,  74, 195, 255u},
    { 74,  72, 198, 255u}, { 72,  70, 200, 255u}, { 70,  68, 202, 255u}, { 68,  66, 204, 255u},
    { 66,  64, 206, 255u}, { 64,  62, 208, 255u}, { 62,  60, 210, 255u}, { 60,  58, 213, 255u},
    { 58,  56, 215, 255u}, { 56,  55, 217, 255u}, { 54,  53, 219, 255u}, { 52,  51, 221, 255u},
    { 50,  49, 223, 255u}, { 48,  47, 226, 255u}, { 46,  45, 228, 255u}, { 44,  43, 230, 255u},
    { 42,  41, 232, 255u}, { 40,  39, 234, 255u}, { 38,  37, 236, 255u}, { 36,  36, 239, 255u},
    { 36,  38, 236, 255u}, { 36,  40, 234, 255u}, { 36,  42, 232, 255u}, { 36,  44, 230, 255u},
    { 36,  46, 228, 255u}, { 36,  48, 226, 255u}, { 36,  51, 223, 255u}, { 36,  53, 221, 255u},
    { 36,  55, 219, 255u}, { 36,  57, 217, 255u}, { 36,  59, 215, 255u}, { 36,  61, 213, 255u},
    { 36,  64, 210, 255u}, { 36,  66, 208, 255u}, { 36,  68, 206, 255u}, { 36,  70, 204, 255u},
    { 36,  72, 202, 255u}, { 36,  74, 200, 255u}, { 36,  76, 198, 255u}, { 36,  79, 195, 255u},
    { 36,  81, 193, 255u}, { 36,  83, 191, 255u}, { 36,  85, 189, 255u}, { 36,  87, 187, 255u},
    { 36,  89, 185, 255u}, { 36,  92, 182, 255u}, { 36,  94, 180, 255u}, { 36,  96, 178, 255u},
    { 36,  98, 176, 255u}, { 36, 100, 174, 255u}, { 36, 102, 172, 255u}, { 36, 105, 170, 255u},
    { 36, 109, 166, 255u}, { 36, 113, 162, 255u}, { 36, 117, 158, 255u}, { 36, 121, 154, 255u},
    { 36, 125, 150, 255u}, { 36, 130, 146, 255u}, { 36, 134, 142, 255u}, { 36, 138, 138, 255u},
    { 36, 142, 134, 255u}, { 36, 146, 130, 255u}, { 36, 151, 127, 255u}, { 36, 155, 123, 255u},
    { 36, 159, 119, 255u}, { 36, 163, 115, 255u}, { 36, 167, 111, 255u}, { 36, 172, 107, 255u},
    { 36, 176, 103, 255u}, { 36, 180,  99, 255u}, { 36, 184,  95, 255u}, { 36, 188,  91, 255u},
    { 36, 192,  87, 255u}, { 36, 197,  84, 255u}, { 36, 201,  80, 255u}, { 36, 205,  76, 255u},
    { 36, 209,  72, 255u}, { 36, 213,  68, 255u}, { 36, 218,  64, 255u}, { 36, 222,  60, 255u},
    { 36, 226,  56, 255u}, { 36, 230,  52, 255u}, { 36, 234,  48, 255u}, { 36, 239,  45, 255u},
    { 42, 239,  44, 255u}, { 48, 239,  44, 255u}, { 54, 239,  44, 255u}, { 60, 239,  43, 255u},
    { 67, 239,  43, 255u}, { 73, 239,  43, 255u}, { 79, 239,  43, 255u}, { 85, 240,  42, 255u},
    { 91, 240,  42, 255u}, { 98, 240,  42, 255u}, {104, 240,  41, 255u}, {110, 240,  41, 255u},
    {116, 240,  41, 255u}, {123, 240,  41, 255u}, {129, 240,  40, 255u}, {135, 241,  40, 255u},
    {141, 241,  40, 255u}, {147, 241,  39, 255u}, {154, 241,  39, 255u}, {160, 241,  39, 255u},
    {166, 241,  39, 255u}, {172, 241,  38, 255u}, {179, 241,  38, 255u}, {185, 242,  38, 255u},
    {191, 242,  37, 255u}, {197, 242,  37, 255u}, {203, 242,  37, 255u}, {210, 242,  37, 255u},
    {216, 242,  36, 255u}, {222, 242,  36, 255u}, {228, 242,  36, 255u}, {235, 243,  36, 255u},
    {235, 239,  36, 255u}, {235, 236,  36, 255u}, {235, 233,  36, 255u}, {235, 230,  36, 255u},
    {235, 227,  36, 255u}, {235, 224,  36, 255u}, {235, 221,  36, 255u}, {235, 218,  36, 255u},
    {235, 215,  36, 255u}, {235, 212,  36, 255u}, {235, 208,  36, 255u}, {235, 205,  36, 255u},
    {235, 202,  36, 255u}, {235, 199,  36, 255u}, {235, 196,  36, 255u}, {236, 193,  36, 255u},
    {236, 190,  36, 255u}, {236, 187,  36, 255u}, {236, 184,  36, 255u}, {236, 181,  36, 255u},
    {236, 178,  36, 255u}, {236, 174,  36, 255u}, {236, 171,  36, 255u}, {236, 168,  36, 255u},
    {236, 165,  36, 255u}, {236, 162,  36, 255u}, {236, 159,  36, 255u}, {236, 156,  36, 255u},
    {236, 153,  36, 255u}, {236, 150,  36, 255u}, {236, 147,  36, 255u}, {237, 144,  36, 255u},
    {237, 140,  36, 255u}, {237, 137,  36, 255u}, {237, 134,  36, 255u}, {237, 131,  36, 255u},
    {237, 128,  36, 255u}, {237, 125,  36, 255u}, {237, 122,  36, 255u}, {237, 119,  36, 255u},
    {237, 116,  36, 255u}, {237, 113,  36, 255u}, {237, 109,  36, 255u}, {237, 106,  36, 255u},
    {237, 103,  36, 255u}, {237, 100,  36, 255u}, {237,  97,  36, 255u}, {238,  94,  36, 255u},
    {238,  91,  36, 255u}, {238,  88,  36, 255u}, {238,  85,  36, 255u}, {238,  82,  36, 255u},
    {238,  79,  36, 255u}, {238,  75,  36, 255u}, {238,  72,  36, 255u}, {238,  69,  36, 255u},
    {238,  66,  36, 255u}, {238,  63,  36, 255u}, {238,  60,  36, 255u}, {238,  57,  36, 255u},
    {238,  54,  36, 255u}, {238,  51,  36, 255u}, {238,  48,  36, 255u}, {239,  45,  36, 255u},
    {236,  45,  37, 255u}, {234,  45,  39, 255u}, {231,  46,  41, 255u}, {229,  46,  43, 255u},
    {226,  46,  44, 255u}, {224,  47,  46, 255u}, {221,  47,  48, 255u}, {219,  47,  50, 255u},
    {216,  48,  51, 255u}, {214,  48,  53, 255u}, {211,  48,  55, 255u}, {209,  49,  57, 255u},
    {207,  49,  59, 255u}, {204,  49,  60, 255u}, {202,  50,  62, 255u}, {199,  50,  64, 255u},
    {197,  50,  66, 255u}, {194,  51,  67, 255u}, {192,  51,  69, 255u}, {189,  51,  71, 255u},
    {187,  52,  73, 255u}, {184,  52,  74, 255u}, {182,  52,  76, 255u}, {180,  53,  78, 255u},
    {177,  53,  80, 255u}, {175,  53,  82, 255u}, {172,  54,  83, 255u}, {170,  54,  85, 255u},
    {167,  54,  87, 255u}, {165,  55,  89, 255u}, {162,  55,  90, 255u}, {160,  55,  92, 255u},
    {157,  56,  94, 255u}, {155,  56,  96, 255u}, {152,  56,  97, 255u}, {150,  57,  99, 255u},
    {148,  57, 101, 255u}, {145,  57, 103, 255u}, {143,  58, 105, 255u}, {140,  58, 106, 255u},
    {138,  58, 108, 255u}, {135,  59, 110, 255u}, {133,  59, 112, 255u}, {130,  59, 113, 255u},
    {128,  60, 115, 255u}, {125,  60, 117, 255u}, {123,  60, 119, 255u}, {121,  61, 121, 255u}
};


const fractus_color_rgba8 *fractus_default_palette(void)
{
    return fractus_default_fractal_palette;
}

#define FRACTUS_CONFIG_MAX_RECORD_BYTES 65536u

static fractus_status fractus_config_fail(FILE *file)
{
    if (file != NULL) {
        fclose(file);
    }
    return FRACTUS_STATUS_ERROR;
}

static fractus_status fractus_config_skip(FILE *file, uint32_t size)
{
    uint8_t buffer[256];

    while (size > 0u) {
        size_t chunk = (size > (uint32_t)sizeof(buffer)) ? sizeof(buffer) : (size_t)size;

        if (fread(buffer, 1u, chunk, file) != chunk) {
            return FRACTUS_STATUS_ERROR;
        }
        size -= (uint32_t)chunk;
    }

    return FRACTUS_STATUS_OK;
}

static int16_t fractus_config_positive_i16(int16_t value, int16_t fallback)
{
    return (value > 0) ? value : fallback;
}

static int16_t fractus_config_range_i16(int16_t value, int16_t minimum, int16_t maximum, int16_t fallback)
{
    if (value < minimum || value > maximum) {
        return fallback;
    }
    return value;
}

static uint32_t fractus_config_seed(uint32_t value, uint32_t fallback)
{
    return (value > 0u) ? value : fallback;
}

static fractus_status fractus_config_read_palette(FILE *file, fractus_color_rgba8 *palette)
{
    uint32_t i;

    for (i = 0u; i < FRACTUS_PALETTE_SPAN; ++i) {
        uint8_t r;
        uint8_t g;
        uint8_t b;

        if (fractus_read_u8(file, &r) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &g) != FRACTUS_STATUS_OK ||
            fractus_read_u8(file, &b) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }

        palette[i].r = r;
        palette[i].g = g;
        palette[i].b = b;
        palette[i].a = 255u;
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_config_write_palette(FILE *file, const fractus_color_rgba8 *palette)
{
    uint32_t i;

    for (i = 0u; i < FRACTUS_PALETTE_SPAN; ++i) {
        if (fractus_write_u8(file, palette[i].r) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, palette[i].g) != FRACTUS_STATUS_OK ||
            fractus_write_u8(file, palette[i].b) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_config_write_u8_record(FILE *file, uint16_t id, uint8_t value)
{
    if (fractus_write_u16_le(file, id) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, 1u) != FRACTUS_STATUS_OK ||
        fractus_write_u8(file, value) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_config_write_i16_record(FILE *file, uint16_t id, int16_t value)
{
    if (fractus_write_u16_le(file, id) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, 2u) != FRACTUS_STATUS_OK ||
        fractus_write_i16_le(file, value) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_config_write_u32_record(FILE *file, uint16_t id, uint32_t value)
{
    if (fractus_write_u16_le(file, id) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, 4u) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, value) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_config_write_palette_record(FILE *file, uint16_t id, const fractus_color_rgba8 *palette)
{
    if (fractus_write_u16_le(file, id) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, FRACTUS_CONFIG_PALETTE_BYTES) != FRACTUS_STATUS_OK ||
        fractus_config_write_palette(file, palette) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    return FRACTUS_STATUS_OK;
}

/* Animation records are independent of struct padding and host byte order. */
#define JULIA_ANIMATION_BYTES (5u + 2u * FRACTUS_ANIMATION_VALUE_COUNT)

static const fractus_julia_animation animation_defaults = {
    .repeat = 1u, .ping_pong = 1u, .seconds = 15,
    .values = {
        [FRACTUS_START_REAL] = -8350,
        [FRACTUS_START_IMAG] = 2321,
        [FRACTUS_END_REAL] = -7450,
        [FRACTUS_END_IMAG] = 1130,
        [FRACTUS_CIRCLE_RADIUS] = 7885,
        [FRACTUS_RADIUS_X] = 7885,
        [FRACTUS_RADIUS_Y] = 5000
    }
};

static void normalize_animation(fractus_julia_animation *a)
{
    if (a->reverse > 1u) a->reverse = animation_defaults.reverse;
    if (a->repeat > 1u) a->repeat = animation_defaults.repeat;
    if (a->ping_pong > 1u) a->ping_pong = animation_defaults.ping_pong;
    a->seconds = fractus_config_range_i16(a->seconds, 1, FRACTUS_ANIMATION_MAX_SECONDS, animation_defaults.seconds);
    for (int i = 0; i < FRACTUS_ANIMATION_VALUE_COUNT; ++i) {
        int16_t minimum = i >= FRACTUS_CIRCLE_RADIUS ? 1 : -FRACTUS_ANIMATION_LIMIT;
        a->values[i] = fractus_config_range_i16(a->values[i], minimum, FRACTUS_ANIMATION_LIMIT,
                                                animation_defaults.values[i]);
    }
}

static fractus_status write_animation(FILE *file, uint16_t id, fractus_julia_animation a)
{
    normalize_animation(&a);
    if (fractus_write_u16_le(file, id) != FRACTUS_STATUS_OK ||
        fractus_write_u32_le(file, JULIA_ANIMATION_BYTES) != FRACTUS_STATUS_OK ||
        fractus_write_u8(file, a.reverse) != FRACTUS_STATUS_OK ||
        fractus_write_u8(file, a.repeat) != FRACTUS_STATUS_OK ||
        fractus_write_u8(file, a.ping_pong) != FRACTUS_STATUS_OK ||
        fractus_write_i16_le(file, a.seconds) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    for (int i = 0; i < FRACTUS_ANIMATION_VALUE_COUNT; ++i) {
        if (fractus_write_i16_le(file, a.values[i]) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }
    return FRACTUS_STATUS_OK;
}

static fractus_status read_animation(FILE *file, fractus_julia_animation *a)
{
    if (fractus_read_u8(file, &a->reverse) != FRACTUS_STATUS_OK ||
        fractus_read_u8(file, &a->repeat) != FRACTUS_STATUS_OK ||
        fractus_read_u8(file, &a->ping_pong) != FRACTUS_STATUS_OK ||
        fractus_read_i16_le(file, &a->seconds) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    for (int i = 0; i < FRACTUS_ANIMATION_VALUE_COUNT; ++i) {
        if (fractus_read_i16_le(file, &a->values[i]) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }
    normalize_animation(a);
    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_config_apply_record(
    FILE *file,
    fractus_config *config,
    uint16_t id,
    uint32_t size)
{
    if (size > FRACTUS_CONFIG_MAX_RECORD_BYTES) {
        return FRACTUS_STATUS_ERROR;
    }

    switch (id) {
    case FRACTUS_CONFIG_RECORD_JULIA_LINEAR:
    case FRACTUS_CONFIG_RECORD_JULIA_CIRCULAR:
    case FRACTUS_CONFIG_RECORD_JULIA_ELLIPTICAL:
        if (size == JULIA_ANIMATION_BYTES) {
            return read_animation(file, &config->julia_animations[id - FRACTUS_CONFIG_RECORD_JULIA_LINEAR]);
        }
        break;
    case FRACTUS_CONFIG_RECORD_DRAWING_VIDEO_MODE:
        if (size == 1u) {
            uint8_t value;
            if (fractus_read_u8(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->drawing_video_mode = fractus_valid_drawing_video_mode(value);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_GRAPHIC_OUTPUT_FORMAT:
        if (size == 1u) {
            uint8_t value;
            if (fractus_read_u8(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->graphic_output_format = fractus_graphic_output_format_normalize(value);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_ITERATIONS:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->iterations = fractus_config_positive_i16(value, 250);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_ESCAPE_RADIUS_SQUARED:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->escape_radius_squared = fractus_config_positive_i16(value, 4);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_BIOMORPH_ITERATIONS:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->biomorph_iterations = fractus_config_positive_i16(value, 250);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_BIOMORPH_ESCAPE_RADIUS_SQUARED:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->biomorph_escape_radius_squared = fractus_config_positive_i16(value, 100);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_BIOMORPH_CUTOFF:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->biomorph_cutoff = fractus_config_positive_i16(value, 10);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_PLASMA_RECTANGULAR_SEED:
        if (size == 4u) {
            uint32_t value;
            if (fractus_read_u32_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->plasma_rectangular_seed = fractus_config_seed(value, 1337u);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_PLASMA_RECTANGULAR_DISPERSION:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->plasma_rectangular_dispersion = fractus_config_range_i16(value, 1, 500, 5);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_SEED:
        if (size == 4u) {
            uint32_t value;
            if (fractus_read_u32_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->plasma_fractint_seed = fractus_config_seed(value, 2718u);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_GRAIN:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->plasma_fractint_grain = fractus_config_range_i16(value, 1, 50, 2);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_SEED:
        if (size == 4u) {
            uint32_t value;
            if (fractus_read_u32_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->plasma_circular_seed = fractus_config_seed(value, 7331u);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_COUNT:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->plasma_circular_count = fractus_config_range_i16(value, 5, 5000, 320);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_RADIUS:
        if (size == 2u) {
            int16_t value;
            if (fractus_read_i16_le(file, &value) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
            config->plasma_circular_radius = fractus_config_range_i16(value, 1, 500, 90);
            return FRACTUS_STATUS_OK;
        }
        break;
    case FRACTUS_CONFIG_RECORD_PALETTE:
        if (size == FRACTUS_CONFIG_PALETTE_BYTES) {
            return fractus_config_read_palette(file, config->palette);
        }
        break;
    case FRACTUS_CONFIG_RECORD_DEFAULT_PALETTE:
        if (size == FRACTUS_CONFIG_PALETTE_BYTES) {
            return fractus_config_read_palette(file, config->default_palette);
        }
        break;
    default:
        break;
    }

    return fractus_config_skip(file, size);
}

fractus_status fractus_config_init_default(fractus_config *config)
{
    uint32_t i;

    if (config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    memset(config, 0, sizeof(*config));
    config->drawing_video_mode = (uint8_t)FRACTUS_DRAWING_VIDEO_MODE_WINDOW_640X480;
    config->graphic_output_format = (uint8_t)FRACTUS_GRAPHIC_OUTPUT_DRSG;
    for (int path = 0; path < FRACTUS_JULIA_PATH_COUNT; ++path) {
        config->julia_animations[path] = animation_defaults;
    }
    config->iterations = 250;
    config->escape_radius_squared = 4;
    config->biomorph_iterations = 250;
    config->biomorph_escape_radius_squared = 100;
    config->biomorph_cutoff = 10;
    config->plasma_rectangular_seed = 1337u;
    config->plasma_rectangular_dispersion = 5;
    config->plasma_fractint_seed = 2718u;
    config->plasma_fractint_grain = 2;
    config->plasma_circular_seed = 7331u;
    config->plasma_circular_count = 320;
    config->plasma_circular_radius = 90;

    for (i = 0u; i < FRACTUS_PALETTE_SPAN; ++i) {
        config->palette[i] = fractus_default_fractal_palette[i];
        config->default_palette[i] = fractus_default_fractal_palette[i];
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_config_load(
    const char *path,
    fractus_config *config)
{
    FILE *file;
    fractus_config loaded;
    uint8_t magic[4];
    uint16_t version;
    uint16_t header_size;

    if (path == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_config_init_default(&loaded) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    file = fopen(path, "rb");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fread(magic, 1u, sizeof(magic), file) != sizeof(magic) ||
        magic[0] != FRACTUS_CONFIG_MAGIC_0 ||
        magic[1] != FRACTUS_CONFIG_MAGIC_1 ||
        magic[2] != FRACTUS_CONFIG_MAGIC_2 ||
        magic[3] != FRACTUS_CONFIG_MAGIC_3) {
        return fractus_config_fail(file);
    }

    if (fractus_read_u16_le(file, &version) != FRACTUS_STATUS_OK ||
        fractus_read_u16_le(file, &header_size) != FRACTUS_STATUS_OK ||
        version != FRACTUS_CONFIG_VERSION ||
        header_size < FRACTUS_CONFIG_HEADER_SIZE ||
        fractus_config_skip(file, (uint32_t)header_size - FRACTUS_CONFIG_HEADER_SIZE) != FRACTUS_STATUS_OK) {
        return fractus_config_fail(file);
    }

    for (;;) {
        uint8_t id_bytes[2];
        uint16_t id;
        uint32_t size;
        size_t read_count = fread(id_bytes, 1u, sizeof(id_bytes), file);

        if (read_count == 0u) {
            break;
        }
        if (read_count != sizeof(id_bytes) ||
            fractus_read_u32_le(file, &size) != FRACTUS_STATUS_OK) {
            return fractus_config_fail(file);
        }

        id = (uint16_t)((uint16_t)id_bytes[0] | ((uint16_t)id_bytes[1] << 8u));
        if (fractus_config_apply_record(file, &loaded, id, size) != FRACTUS_STATUS_OK) {
            return fractus_config_fail(file);
        }
    }

    fclose(file);
    *config = loaded;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_config_save(
    const char *path,
    const fractus_config *config)
{
    FILE *file;
    uint8_t magic[4];

    if (path == NULL || config == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    file = fopen(path, "wb");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    magic[0] = FRACTUS_CONFIG_MAGIC_0;
    magic[1] = FRACTUS_CONFIG_MAGIC_1;
    magic[2] = FRACTUS_CONFIG_MAGIC_2;
    magic[3] = FRACTUS_CONFIG_MAGIC_3;
    if (fwrite(magic, 1u, sizeof(magic), file) != sizeof(magic) ||
        fractus_write_u16_le(file, (uint16_t)FRACTUS_CONFIG_VERSION) != FRACTUS_STATUS_OK ||
        fractus_write_u16_le(file, (uint16_t)FRACTUS_CONFIG_HEADER_SIZE) != FRACTUS_STATUS_OK ||
        fractus_config_write_u8_record(file, FRACTUS_CONFIG_RECORD_DRAWING_VIDEO_MODE, fractus_valid_drawing_video_mode(config->drawing_video_mode)) != FRACTUS_STATUS_OK ||
        fractus_config_write_u8_record(file, FRACTUS_CONFIG_RECORD_GRAPHIC_OUTPUT_FORMAT, fractus_graphic_output_format_normalize(config->graphic_output_format)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_ITERATIONS, fractus_config_positive_i16(config->iterations, 250)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_ESCAPE_RADIUS_SQUARED, fractus_config_positive_i16(config->escape_radius_squared, 4)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_BIOMORPH_ITERATIONS, fractus_config_positive_i16(config->biomorph_iterations, 250)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_BIOMORPH_ESCAPE_RADIUS_SQUARED, fractus_config_positive_i16(config->biomorph_escape_radius_squared, 100)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_BIOMORPH_CUTOFF, fractus_config_positive_i16(config->biomorph_cutoff, 10)) != FRACTUS_STATUS_OK ||
        fractus_config_write_u32_record(file, FRACTUS_CONFIG_RECORD_PLASMA_RECTANGULAR_SEED, fractus_config_seed(config->plasma_rectangular_seed, 1337u)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_PLASMA_RECTANGULAR_DISPERSION, fractus_config_range_i16(config->plasma_rectangular_dispersion, 1, 500, 5)) != FRACTUS_STATUS_OK ||
        fractus_config_write_u32_record(file, FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_SEED, fractus_config_seed(config->plasma_fractint_seed, 2718u)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_GRAIN, fractus_config_range_i16(config->plasma_fractint_grain, 1, 50, 2)) != FRACTUS_STATUS_OK ||
        fractus_config_write_u32_record(file, FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_SEED, fractus_config_seed(config->plasma_circular_seed, 7331u)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_COUNT, fractus_config_range_i16(config->plasma_circular_count, 5, 5000, 320)) != FRACTUS_STATUS_OK ||
        fractus_config_write_i16_record(file, FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_RADIUS, fractus_config_range_i16(config->plasma_circular_radius, 1, 500, 90)) != FRACTUS_STATUS_OK ||
        fractus_config_write_palette_record(file, FRACTUS_CONFIG_RECORD_PALETTE, config->palette) != FRACTUS_STATUS_OK ||
        fractus_config_write_palette_record(file, FRACTUS_CONFIG_RECORD_DEFAULT_PALETTE, config->default_palette) != FRACTUS_STATUS_OK) {
        return fractus_config_fail(file);
    }

    for (int path = 0; path < FRACTUS_JULIA_PATH_COUNT; ++path) {
        uint16_t id = (uint16_t)(FRACTUS_CONFIG_RECORD_JULIA_LINEAR + path);
        if (write_animation(file, id, config->julia_animations[path]) != FRACTUS_STATUS_OK) {
            return fractus_config_fail(file);
        }
    }
    return fclose(file) == 0 ? FRACTUS_STATUS_OK : FRACTUS_STATUS_ERROR;
}
