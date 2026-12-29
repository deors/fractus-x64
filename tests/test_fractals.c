#include "test_common.h"
#include "core/plane.h"
#include "core/curves.h"
#include "core/julia_animation.h"
#include <math.h>
#include "core/fractal.h"
#include "base/framebuffer.h"

#include <string.h>

static int test_mandelbrot_rendering(void)
{
    fractus_framebuffer fb;
    fractus_size_u32 size = {80, 60};
    fractus_mandelbrot_params mandel_params;
    fractus_mandelbrot_dem_params dem_params;

    TEST_ASSERT(fractus_framebuffer_init(&fb, size) == FRACTUS_STATUS_OK, "Framebuffer init failed");

    /* Mandelbrot escape-time (Color mode 0 and 1) */
    mandel_params = (fractus_mandelbrot_params){
        -2.0, 0.5, -1.25, 1.25,
        100u, 4.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
        FRACTUS_MANDELBROT_COLOR_ESCAPE,
        FRACTUS_HP_WINDOW_ZERO
    };
    TEST_ASSERT(fractus_fractal_render_mandelbrot(&fb, &mandel_params) == FRACTUS_STATUS_OK, "Mandelbrot color mode 0 failed");

    mandel_params.color_mode = FRACTUS_MANDELBROT_COLOR_SMOOTH;
    TEST_ASSERT(fractus_fractal_render_mandelbrot(&fb, &mandel_params) == FRACTUS_STATUS_OK, "Mandelbrot color mode 1 failed");

    /* Mandelbrot DEM (Distance Estimation Method) */
    dem_params = (fractus_mandelbrot_dem_params){
        -2.0, 0.5, -1.25, 1.25,
        100u, 100.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
        FRACTUS_MANDELBROT_DEM_COLOR_BOUNDARY,
        FRACTUS_HP_WINDOW_ZERO
    };
    TEST_ASSERT(fractus_fractal_render_mandelbrot_dem(&fb, &dem_params) == FRACTUS_STATUS_OK, "Mandelbrot DEM color mode 0 failed");

    dem_params.color_mode = FRACTUS_MANDELBROT_DEM_COLOR_GRADIENT;
    TEST_ASSERT(fractus_fractal_render_mandelbrot_dem(&fb, &dem_params) == FRACTUS_STATUS_OK, "Mandelbrot DEM color mode 1 failed");

    fractus_framebuffer_shutdown(&fb);
    return 1;
}

static int test_julia_rendering(void)
{
    fractus_framebuffer fb;
    fractus_size_u32 size = {80, 60};
    fractus_julia_params julia_params;
    fractus_julia_dem_params dem_params;

    TEST_ASSERT(fractus_framebuffer_init(&fb, size) == FRACTUS_STATUS_OK, "Framebuffer init failed");

    /* Julia escape-time */
    julia_params = (fractus_julia_params){
        -1.5, 1.5, -1.2, 1.2,
        -0.7, 0.27015,
        100u, 4.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
        FRACTUS_JULIA_COLOR_ESCAPE,
        FRACTUS_HP_WINDOW_ZERO
    };
    TEST_ASSERT(fractus_fractal_render_julia(&fb, &julia_params) == FRACTUS_STATUS_OK, "Julia color mode 0 failed");

    julia_params.color_mode = FRACTUS_JULIA_COLOR_SMOOTH;
    TEST_ASSERT(fractus_fractal_render_julia(&fb, &julia_params) == FRACTUS_STATUS_OK, "Julia color mode 1 failed");

    /* Julia DEM */
    dem_params = (fractus_julia_dem_params){
        -1.5, 1.5, -1.2, 1.2,
        -0.7, 0.27015,
        100u, 100.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
        FRACTUS_JULIA_DEM_COLOR_BOUNDARY,
        FRACTUS_HP_WINDOW_ZERO
    };
    TEST_ASSERT(fractus_fractal_render_julia_dem(&fb, &dem_params) == FRACTUS_STATUS_OK, "Julia DEM color mode 0 failed");

    dem_params.color_mode = FRACTUS_JULIA_DEM_COLOR_GRADIENT;
    TEST_ASSERT(fractus_fractal_render_julia_dem(&fb, &dem_params) == FRACTUS_STATUS_OK, "Julia DEM color mode 1 failed");

    fractus_framebuffer_shutdown(&fb);
    return 1;
}

static int test_plasma_rendering(void)
{
    fractus_framebuffer fb1;
    fractus_framebuffer fb2;
    fractus_size_u32 size = {80, 60};
    fractus_plasma_params rect_params;
    fractus_plasma_circular_params circ_params;
    uint32_t x, y;

    TEST_ASSERT(fractus_framebuffer_init(&fb1, size) == FRACTUS_STATUS_OK, "Framebuffer 1 init failed");
    TEST_ASSERT(fractus_framebuffer_init(&fb2, size) == FRACTUS_STATUS_OK, "Framebuffer 2 init failed");

    /* Rectangular plasma */
    rect_params = (fractus_plasma_params){
        1337u, 25, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN
    };
    TEST_ASSERT(fractus_fractal_render_plasma(&fb1, &rect_params) == FRACTUS_STATUS_OK, "Plasma rectangular render failed");
    TEST_ASSERT(fractus_fractal_render_plasma(&fb2, &rect_params) == FRACTUS_STATUS_OK, "Plasma rectangular render 2 failed");

    /* Verify determinism: same seed produces identical pixels */
    for (y = 0; y < size.height; ++y) {
        for (x = 0; x < size.width; ++x) {
            uint8_t p1 = 0, p2 = 0;
            TEST_ASSERT(fractus_framebuffer_get_pixel(&fb1, x, y, &p1) == FRACTUS_STATUS_OK, "Get pixel fb1 failed");
            TEST_ASSERT(fractus_framebuffer_get_pixel(&fb2, x, y, &p2) == FRACTUS_STATUS_OK, "Get pixel fb2 failed");
            TEST_ASSERT_EQUAL_INT(p1, p2, "Plasma deterministic pixel mismatch");
            TEST_ASSERT(p1 >= 1u, "Plasma rectangular wrote the empty index");
        }
    }

    /* Circular plasma */
    circ_params = (fractus_plasma_circular_params){
        1337u, 50, 40, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN
    };
    TEST_ASSERT(fractus_fractal_render_plasma_circular(&fb1, &circ_params) == FRACTUS_STATUS_OK, "Plasma circular render failed");
    TEST_ASSERT(fractus_fractal_render_plasma_circular(&fb2, &circ_params) == FRACTUS_STATUS_OK, "Plasma circular render 2 failed");

    for (y = 0; y < size.height; ++y) {
        for (x = 0; x < size.width; ++x) {
            uint8_t p1 = 0, p2 = 0;
            TEST_ASSERT(fractus_framebuffer_get_pixel(&fb1, x, y, &p1) == FRACTUS_STATUS_OK, "Get pixel fb1 failed");
            TEST_ASSERT(fractus_framebuffer_get_pixel(&fb2, x, y, &p2) == FRACTUS_STATUS_OK, "Get pixel fb2 failed");
            TEST_ASSERT_EQUAL_INT(p1, p2, "Plasma circular deterministic pixel mismatch");
        }
    }

    fractus_framebuffer_shutdown(&fb1);
    fractus_framebuffer_shutdown(&fb2);
    return 1;
}

/* Same parameters as dibujos/fractus0003.drsg. Index 0 is the unpainted
   sentinel: a clamped sample must stay in 1..255 and must not be rewritten
   after its neighbors have been filled. */
static int test_plasma_rectangular_gradient(void)
{
    fractus_framebuffer fb;
    fractus_size_u32 size = {2880u, 1800u};
    fractus_plasma_params params = {1337u, 5, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN};
    uint32_t x;
    uint32_t y;

    TEST_ASSERT(fractus_framebuffer_init(&fb, size) == FRACTUS_STATUS_OK, "Large plasma framebuffer init failed");
    TEST_ASSERT(fractus_fractal_render_plasma(&fb, &params) == FRACTUS_STATUS_OK, "Large plasma rectangular render failed");

    for (y = 0u; y < size.height; ++y) {
        const uint8_t *row = fb.index_pixels + (size_t)y * fb.pitch_pixels;
        const uint8_t *above = (y > 0u) ? row - fb.pitch_pixels : NULL;
        const uint8_t *below = (y + 1u < size.height) ? row + fb.pitch_pixels : NULL;

        for (x = 0u; x < size.width; ++x) {
            uint8_t color = row[x];

            if (color == 0u) {
                printf("  empty plasma index at %u,%u\n", x, y);
                fractus_framebuffer_shutdown(&fb);
                TEST_ASSERT(0, "Plasma rectangular wrote the empty index");
            }

            if (above == NULL || below == NULL || x == 0u || x + 1u >= size.width) {
                continue;
            }

            if (abs((int)row[x - 1u] - (int)row[x + 1u]) <= 12 &&
                abs((int)color - (int)row[x - 1u]) >= 20 &&
                abs((int)color - (int)row[x + 1u]) >= 20 &&
                (abs((int)color - (int)above[x]) <= 12 || abs((int)color - (int)below[x]) <= 12)) {
                printf(
                    "  torn plasma pixel at %u,%u index %u neighbors %u %u %u %u\n",
                    x,
                    y,
                    color,
                    row[x - 1u],
                    row[x + 1u],
                    above[x],
                    below[x]);
                fractus_framebuffer_shutdown(&fb);
                TEST_ASSERT(0, "Plasma rectangular tore the gradient");
            }
        }
    }

    fractus_framebuffer_shutdown(&fb);
    return 1;
}

/* Fractint plasma: grain is resolution-independent. The first rectangle's
   edge midpoints and center match across sizes, and the center is the mean
   of those four midpoints. */
static int test_plasma_fractint(void)
{
    fractus_framebuffer small_a;
    fractus_framebuffer small_b;
    fractus_framebuffer wide;
    fractus_size_u32 small = {80u, 60u};
    fractus_size_u32 large = {400u, 200u};
    fractus_plasma_params params = {1337u, 2, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN};
    uint32_t x;
    uint32_t y;
    uint8_t top_s = 0u;
    uint8_t right_s = 0u;
    uint8_t bottom_s = 0u;
    uint8_t left_s = 0u;
    uint8_t center_s = 0u;
    uint8_t top_l = 0u;
    uint8_t right_l = 0u;
    uint8_t bottom_l = 0u;
    uint8_t left_l = 0u;
    uint8_t center_l = 0u;
    uint8_t corner_00 = 0u;
    uint8_t corner_10 = 0u;
    uint8_t corner_11 = 0u;
    uint8_t corner_01 = 0u;
    uint32_t edge_mean;
    uint32_t corner_mean;

    TEST_ASSERT(fractus_framebuffer_init(&small_a, small) == FRACTUS_STATUS_OK, "Fractint framebuffer init failed");
    TEST_ASSERT(fractus_framebuffer_init(&small_b, small) == FRACTUS_STATUS_OK, "Fractint framebuffer 2 init failed");
    TEST_ASSERT(fractus_framebuffer_init(&wide, large) == FRACTUS_STATUS_OK, "Fractint wide framebuffer init failed");
    TEST_ASSERT(fractus_fractal_render_plasma_fractint(&small_a, &params) == FRACTUS_STATUS_OK, "Fractint plasma render failed");
    TEST_ASSERT(fractus_fractal_render_plasma_fractint(&small_b, &params) == FRACTUS_STATUS_OK, "Fractint plasma render 2 failed");
    TEST_ASSERT(fractus_fractal_render_plasma_fractint(&wide, &params) == FRACTUS_STATUS_OK, "Fractint wide plasma render failed");

    for (y = 0u; y < small.height; ++y) {
        for (x = 0u; x < small.width; ++x) {
            uint8_t p1 = 0u;
            uint8_t p2 = 0u;
            TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, x, y, &p1) == FRACTUS_STATUS_OK, "Get fractint pixel failed");
            TEST_ASSERT(fractus_framebuffer_get_pixel(&small_b, x, y, &p2) == FRACTUS_STATUS_OK, "Get fractint pixel 2 failed");
            TEST_ASSERT_EQUAL_INT(p1, p2, "Fractint plasma deterministic pixel mismatch");
            TEST_ASSERT(p1 >= 1u, "Fractint plasma wrote the empty index");
        }
    }

    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 39u, 0u, &top_s) == FRACTUS_STATUS_OK, "Fractint small top failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 79u, 29u, &right_s) == FRACTUS_STATUS_OK, "Fractint small right failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 39u, 59u, &bottom_s) == FRACTUS_STATUS_OK, "Fractint small bottom failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 0u, 29u, &left_s) == FRACTUS_STATUS_OK, "Fractint small left failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 39u, 29u, &center_s) == FRACTUS_STATUS_OK, "Fractint small center failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&wide, 199u, 0u, &top_l) == FRACTUS_STATUS_OK, "Fractint wide top failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&wide, 399u, 99u, &right_l) == FRACTUS_STATUS_OK, "Fractint wide right failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&wide, 199u, 199u, &bottom_l) == FRACTUS_STATUS_OK, "Fractint wide bottom failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&wide, 0u, 99u, &left_l) == FRACTUS_STATUS_OK, "Fractint wide left failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&wide, 199u, 99u, &center_l) == FRACTUS_STATUS_OK, "Fractint wide center failed");
    TEST_ASSERT_EQUAL_INT(top_s, top_l, "Fractint top midpoint depends on the pixel span");
    TEST_ASSERT_EQUAL_INT(right_s, right_l, "Fractint right midpoint depends on the pixel span");
    TEST_ASSERT_EQUAL_INT(bottom_s, bottom_l, "Fractint bottom midpoint depends on the pixel span");
    TEST_ASSERT_EQUAL_INT(left_s, left_l, "Fractint left midpoint depends on the pixel span");
    TEST_ASSERT_EQUAL_INT(center_s, center_l, "Fractint center depends on the pixel span");

    edge_mean = ((uint32_t)top_s + (uint32_t)right_s + (uint32_t)bottom_s + (uint32_t)left_s + 2u) >> 2;
    TEST_ASSERT_EQUAL_INT((int)edge_mean, (int)center_s, "Fractint center is not the edge-midpoint mean");

    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 0u, 0u, &corner_00) == FRACTUS_STATUS_OK, "Fractint corner 00 failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 79u, 0u, &corner_10) == FRACTUS_STATUS_OK, "Fractint corner 10 failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 79u, 59u, &corner_11) == FRACTUS_STATUS_OK, "Fractint corner 11 failed");
    TEST_ASSERT(fractus_framebuffer_get_pixel(&small_a, 0u, 59u, &corner_01) == FRACTUS_STATUS_OK, "Fractint corner 01 failed");
    corner_mean = ((uint32_t)corner_00 + (uint32_t)corner_10 + (uint32_t)corner_11 + (uint32_t)corner_01 + 2u) >> 2;
    if (center_s == corner_mean) {
        printf(
            "  fractint center %u matches the corner mean; edges %u %u %u %u corners %u %u %u %u\n",
            center_s,
            top_s,
            right_s,
            bottom_s,
            left_s,
            corner_00,
            corner_10,
            corner_11,
            corner_01);
    }
    TEST_ASSERT(center_s != corner_mean, "Fractint center collapsed to the corner mean");

    fractus_framebuffer_shutdown(&small_a);
    fractus_framebuffer_shutdown(&small_b);
    fractus_framebuffer_shutdown(&wide);
    return 1;
}

static int test_palette_cycling(void)
{
    fractus_framebuffer fb;
    fractus_size_u32 size = {80, 60};
    fractus_color_rgba8 original_entry_0;
    fractus_color_rgba8 original_entry_1;
    fractus_color_rgba8 original_entry_255;
    uint32_t i;

    TEST_ASSERT(fractus_framebuffer_init(&fb, size) == FRACTUS_STATUS_OK, "Framebuffer init failed");

    original_entry_0 = fb.palette.entries[0];
    original_entry_1 = fb.palette.entries[1];
    original_entry_255 = fb.palette.entries[255];

    TEST_ASSERT(fractus_framebuffer_cycle_palette(&fb, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, 1) == FRACTUS_STATUS_OK, "Cycle palette forward failed");
    TEST_ASSERT_EQUAL_INT(original_entry_255.r, fb.palette.entries[0].r, "Entry 0 should have old entry 255");
    TEST_ASSERT_EQUAL_INT(original_entry_0.r, fb.palette.entries[1].r, "Entry 1 should have old entry 0");

    for (i = 0; i < FRACTUS_PALETTE_SPAN - 1u; ++i) {
        TEST_ASSERT(fractus_framebuffer_cycle_palette(&fb, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, 1) == FRACTUS_STATUS_OK, "Cycle palette step failed");
    }
    TEST_ASSERT_EQUAL_INT(original_entry_0.r, fb.palette.entries[0].r, "Entry 0 should match original after full loop");
    TEST_ASSERT_EQUAL_INT(original_entry_255.r, fb.palette.entries[255].r, "Entry 255 should match original after full loop");

    original_entry_0 = fb.palette.entries[0];
    original_entry_1 = fb.palette.entries[1];
    TEST_ASSERT(fractus_framebuffer_cycle_palette(&fb, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, -1) == FRACTUS_STATUS_OK, "Cycle palette backward failed");
    TEST_ASSERT_EQUAL_INT(original_entry_1.r, fb.palette.entries[0].r, "Entry 0 should have old entry 1 when cycling backward");
    TEST_ASSERT_EQUAL_INT(original_entry_0.r, fb.palette.entries[255].r, "Entry 255 should have old entry 0 when cycling backward");

    /* Test invalid arguments */
    TEST_ASSERT(fractus_framebuffer_cycle_palette(NULL, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, 1) == FRACTUS_STATUS_INVALID_ARGUMENT, "Null check failed");
    TEST_ASSERT(fractus_framebuffer_cycle_palette(&fb, FRACTUS_PALETTE_OFFSET, 1u, 1) == FRACTUS_STATUS_INVALID_ARGUMENT, "Span < 2 check failed");
    TEST_ASSERT(fractus_palette_cycle(NULL, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, 1) == FRACTUS_STATUS_INVALID_ARGUMENT, "Palette null check failed");

    fractus_framebuffer_shutdown(&fb);
    return 1;
}

static int stop_map(void *user, uint32_t done, uint32_t total)
{
    *(uint32_t *)user = total;
    return done >= 1;
}

static int test_koch_rendering(void)
{
    uint8_t pixels[101 * 105];
    memset(pixels, 42, sizeof pixels);
    fractus_framebuffer fb = {.initialized = 1, .size = {101,101}, .pitch_pixels = 105, .index_pixels = pixels};
    fractus_curve_params p = {.level = 1, .width = 1};
    fractus_attractor_window visible;
    TEST_ASSERT(fractus_render_koch(&fb, &p, NULL, &visible) == FRACTUS_STATUS_OK && visible.enabled,
        "Koch automatic framing");
    TEST_ASSERT(pixels[5*105+50] && pixels[95*105+50] && !pixels[50*105+50], "Koch vertical tips and centre");
    for (int i = 0; i < 4; ++i) {
        int x = i % 2 ? 89 : 11, y = i < 2 ? 27 : 72;
        TEST_ASSERT(pixels[y*105+x] || pixels[(y+1)*105+x], "Koch lateral tips");
    }
    p.window = (fractus_attractor_window){1, -0.8, -0.7, -0.55, -0.45};
    p.width = 6;
    TEST_ASSERT(fractus_render_koch(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Clipped Koch edge");
    int thickness = 0;
    for (int y = 0; y < 101; ++y) {
        thickness += pixels[y*105+50] != 0;
        TEST_ASSERT(pixels[y*105+101] == 42, "Koch preserves row padding");
    }
    TEST_ASSERT(thickness == 6, "Koch pen width");
    p.window.enabled = 0;
    p.level = FRACTUS_KOCH_MAX_LEVEL;
    uint32_t total = 0;
    fractus_render_progress stop = {stop_map, &total};
    TEST_ASSERT(fractus_render_koch(&fb, &p, &stop, NULL) == FRACTUS_STATUS_CANCELLED &&
        total > 2000000000u, "Cancel largest Koch snowflake");
    p.level = 0;
    TEST_ASSERT(fractus_render_koch(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT, "Invalid Koch level");
    return 1;
}

static int test_sierpinski_triangle(void)
{
    uint8_t pixels[161 * 165];
    memset(pixels, 42, sizeof pixels);
    fractus_framebuffer fb = {.initialized = 1, .size = {161,161}, .pitch_pixels = 165, .index_pixels = pixels};
    fractus_curve_params p = {.level = 1, .width = 1, .window = {1, -1, 1, -1, 1}};
    fractus_attractor_window visible;
    TEST_ASSERT(fractus_render_sierpinski_triangle(&fb, &p, NULL, &visible) == FRACTUS_STATUS_OK,
        "Sierpinski level one");
    TEST_ASSERT(pixels[20*165+80] && pixels[140*165+11] && pixels[140*165+149], "Outer vertices");
    TEST_ASSERT(pixels[80*165+80] && !pixels[100*165+80] && !pixels[50*165+80], "Central hole");
    p.level = 2;
    TEST_ASSERT(fractus_render_sierpinski_triangle(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        pixels[50*165+80] && !pixels[100*165+80], "Subdivision keeps central hole");
    uint8_t color = pixels[50*165+80];
    p.window = (fractus_attractor_window){1, -0.1, 0.1, 0.275, 0.475};
    p.width = 4;
    TEST_ASSERT(fractus_render_sierpinski_triangle(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Triangle zoom");
    int thickness = 0;
    for (int y = 0; y < 161; ++y) {
        thickness += pixels[y*165+80] == color;
        TEST_ASSERT(pixels[y*165+161] == 42, "Triangle preserves padding");
    }
    TEST_ASSERT(thickness == 4, "Triangle colour and width after clipping");
    p.window.enabled = 0;
    p.level = 6;
    TEST_ASSERT(fractus_render_sierpinski_triangle(&fb, &p, NULL, &visible) == FRACTUS_STATUS_OK &&
        visible.enabled && fabs(visible.xmax - visible.ymax) < 1e-10, "Triangle automatic scale");
    uint32_t total = 0;
    fractus_render_progress stop = {stop_map, &total};
    p.level = FRACTUS_TRIANGLE_MAX_LEVEL;
    TEST_ASSERT(fractus_render_sierpinski_triangle(&fb, &p, &stop, NULL) == FRACTUS_STATUS_CANCELLED &&
        total > 2000000000u, "Cancel largest triangle");
    ++p.level;
    TEST_ASSERT(fractus_render_sierpinski_triangle(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT,
        "Triangle level limit");
    return 1;
}

static int test_sierpinski_carpet(void)
{
    uint8_t pixels[181 * 185];
    memset(pixels, 42, sizeof pixels);
    fractus_framebuffer fb = {.initialized = 1, .size = {181,181}, .pitch_pixels = 185, .index_pixels = pixels};
    fractus_curve_params p = {.level = 1, .width = 1, .window = {1, -1, 1, -1, 1}};
    fractus_attractor_window visible;
    TEST_ASSERT(fractus_render_sierpinski_carpet(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK,
        "Sierpinski carpet level one");
    TEST_ASSERT(pixels[0] && pixels[180*185+180] && pixels[90*185+60] && pixels[60*185+90] &&
        !pixels[90*185+90] && !pixels[30*185+20], "Outer square and central opening");
    p.level = 2;
    TEST_ASSERT(fractus_render_sierpinski_carpet(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        pixels[30*185+20] && !pixels[30*185+30] && !pixels[90*185+80], "Only retained squares subdivide");
    uint8_t color = pixels[30*185+20];
    p.window = (fractus_attractor_window){1, -8.0/9, -6.0/9, 5.0/9, 7.0/9};
    p.width = 4;
    TEST_ASSERT(fractus_render_sierpinski_carpet(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Carpet zoom");
    int thickness = 0;
    for (int i = 0; i < 181; ++i) {
        thickness += pixels[90*185+i] == color;
        TEST_ASSERT(pixels[i*185+181] == 42, "Carpet preserves padding");
    }
    TEST_ASSERT(thickness == 4, "Carpet colour and width after zoom");
    p.window.enabled = 0;
    p.level = FRACTUS_CARPET_MAX_LEVEL;
    uint32_t total = 0;
    fractus_render_progress stop = {stop_map, &total};
    TEST_ASSERT(fractus_render_sierpinski_carpet(&fb, &p, &stop, NULL) == FRACTUS_STATUS_CANCELLED &&
        total > 2000000000u, "Cancel largest carpet");
    p.level = 4;
    TEST_ASSERT(fractus_render_sierpinski_carpet(&fb, &p, NULL, &visible) == FRACTUS_STATUS_OK &&
        visible.enabled && visible.xmax == visible.ymax && visible.xmax > 1, "Square automatic framing");
    p.level = FRACTUS_CARPET_MAX_LEVEL + 1;
    TEST_ASSERT(fractus_render_sierpinski_carpet(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT,
        "Carpet level limit");
    return 1;
}

static int test_deep_curve_zoom(void)
{
    uint8_t pixels[201 * 201], previous[sizeof pixels];
    fractus_framebuffer fb = {.initialized = 1, .size = {201,201}, .pitch_pixels = 201, .index_pixels = pixels};
    const struct {
        fractus_status (*render)(fractus_framebuffer *, const fractus_curve_params *,
            const fractus_render_progress *, fractus_attractor_window *);
        int old_level, maximum;
        double x, y;
    } cases[] = {
        {fractus_render_koch, 10, FRACTUS_KOCH_MAX_LEVEL, 0, 1},
        {fractus_render_sierpinski_triangle, 13, FRACTUS_TRIANGLE_MAX_LEVEL, 0, 0.75},
        {fractus_render_sierpinski_carpet, 7, FRACTUS_CARPET_MAX_LEVEL, -1, 1},
        {fractus_render_heighway_dragon, 21, FRACTUS_DRAGON_MAX_LEVEL, -5.0/6, -1.0/3},
        {fractus_render_peano, 7, FRACTUS_PEANO_MAX_LEVEL, 0, 0},
        {fractus_render_hilbert_2d, 11, FRACTUS_HILBERT_2D_MAX_LEVEL, 0, 0},
        {fractus_render_gosper, 8, FRACTUS_GOSPER_MAX_LEVEL, -1, 1 / sqrt(3.0)},
        {fractus_render_levy_c, 21, FRACTUS_LEVY_MAX_LEVEL, 0.75, -1}
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        double x = cases[i].x, y = cases[i].y, delta = 1e-7;
        fractus_curve_params p = {.width = 1, .level = cases[i].old_level,
            .window = {1, x - delta, x + delta, y - delta, y + delta}};
        TEST_ASSERT(cases[i].render(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Original curve detail");
        memcpy(previous, pixels, sizeof previous);
        p.level = cases[i].maximum;
        TEST_ASSERT(cases[i].render(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Deep curve zoom");
        int added = 0;
        for (size_t j = 0; j < sizeof pixels; ++j) added += pixels[j] && !previous[j];
        TEST_ASSERT(added > 100, "Zoom reveals new geometry beyond the previous maximum");
        p.window.enabled = 0;
        TEST_ASSERT(cases[i].render(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Maximum level overview");
    }
    return 1;
}

static int test_dragon(void)
{
    uint8_t pixels[201 * 201];
    fractus_framebuffer fb = {.initialized = 1, .size = {201,201}, .pitch_pixels = 201, .index_pixels = pixels};
    fractus_curve_params p = {.width = 1, .level = 2, .window = {1, -5.0/6, 7.0/6, -1.0/3, 5.0/3}};
    TEST_ASSERT(fractus_render_heighway_dragon(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Second fold");
    TEST_ASSERT(pixels[150*201] && pixels[100*201+50] && pixels[150*201+100] &&
        pixels[200*201+150] && !pixels[150*201+200], "Second fold goes up, right, down, right");
    /* Automatic framing gives a 120 px initial segment. The last visible
       folds at widths 1 and 2 have lengths 3.75 and 7.5 px respectively. */
    p.window.enabled = 0;
    uint8_t reference[sizeof pixels];
    for (int width = 1; width <= 2; ++width) {
        p.width = width;
        p.level = width == 1 ? 10 : 8;
        TEST_ASSERT(fractus_render_heighway_dragon(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Visible folds");
        memcpy(reference, pixels, sizeof pixels);
        p.level = FRACTUS_DRAGON_MAX_LEVEL;
        TEST_ASSERT(fractus_render_heighway_dragon(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Dragon overview");
        for (size_t i = 0; i < sizeof pixels; ++i)
            TEST_ASSERT(!!reference[i] == !!pixels[i], "High levels preserve visible gaps between strokes");
    }
    p.level = FRACTUS_DRAGON_MAX_LEVEL + 1;
    TEST_ASSERT(fractus_render_heighway_dragon(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT,
        "Dragon level limit");
    return 1;
}

static int test_peano(void)
{
    uint8_t pixels[181 * 181], reference[sizeof pixels];
    fractus_framebuffer fb = {.initialized = 1, .size = {181,181}, .pitch_pixels = 181, .index_pixels = pixels};
    fractus_curve_params p = {.width = 1, .level = 2, .window = {1,-1,1,-1,1}};
    TEST_ASSERT(fractus_render_peano(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Peano second level");
    for (int y = 10; y < 181; y += 20)
        for (int x = 10; x < 181; x += 20)
            TEST_ASSERT(pixels[y*181+x], "Visits every cell centre");
    int ink = 0;
    for (size_t i = 0; i < sizeof pixels; ++i) ink += !!pixels[i];
    TEST_ASSERT(ink == 80*20 + 1 && pixels[170*181+10] == 31 && pixels[10*181+170] == 255,
        "80 adjoining segments between opposite corners");
    p.level = 3;
    TEST_ASSERT(fractus_render_peano(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Peano reference");
    memcpy(reference, pixels, sizeof pixels);
    p.level = FRACTUS_PEANO_MAX_LEVEL;
    TEST_ASSERT(fractus_render_peano(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        !memcmp(reference, pixels, sizeof pixels), "Preserve gaps at high levels");
    fb.size = (fractus_size_u32){41,41};
    p.window = (fractus_attractor_window){1,-2.0/9,2.0/9,-2.0/9,2.0/9};
    TEST_ASSERT(fractus_render_peano(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Peano crop");
    for (int y = 0; y < 41; ++y)
        TEST_ASSERT(!memcmp(pixels + y*181, reference + (70+y)*181 + 70, 41), "Clipped connectors and colours");
    p.level++;
    TEST_ASSERT(fractus_render_peano(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT, "Peano level limit");
    return 1;
}

static int test_hilbert_2d(void)
{
    uint8_t pixels[257 * 257], reference[sizeof pixels];
    fractus_framebuffer fb = {.initialized = 1, .size = {257,257}, .pitch_pixels = 257, .index_pixels = pixels};
    fractus_curve_params p = {.width = 1, .level = 2, .window = {1,-1,1,-1,1}};
    TEST_ASSERT(fractus_render_hilbert_2d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Hilbert second level");
    for (int y = 32; y < 257; y += 64)
        for (int x = 32; x < 257; x += 64)
            TEST_ASSERT(pixels[y*257+x], "Hilbert visits every cell centre");
    int ink = 0;
    for (size_t i = 0; i < sizeof pixels; ++i) ink += !!pixels[i];
    TEST_ASSERT(ink == 15*64 + 1 && pixels[224*257+32] == 31 && pixels[224*257+224] == 255 &&
        pixels[96*257+128] && !pixels[224*257+128], "Rotated quadrants and open base");
    p.level = 6;
    TEST_ASSERT(fractus_render_hilbert_2d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Hilbert reference");
    memcpy(reference, pixels, sizeof pixels);
    p.level = FRACTUS_HILBERT_2D_MAX_LEVEL;
    TEST_ASSERT(fractus_render_hilbert_2d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        !memcmp(reference, pixels, sizeof pixels), "Preserve gaps at high levels");
    fb.size = (fractus_size_u32){65,65};
    p.window = (fractus_attractor_window){1,-0.125,0.375,-0.5,0};
    TEST_ASSERT(fractus_render_hilbert_2d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Hilbert crop");
    for (int y = 0; y < 65; ++y)
        TEST_ASSERT(!memcmp(pixels + y*257, reference + (128+y)*257 + 112, 65), "Hilbert clipped connectors and colours");
    p.level++;
    TEST_ASSERT(fractus_render_hilbert_2d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT, "Hilbert level limit");
    return 1;
}

static int test_hilbert_3d(void)
{
    uint8_t pixels[257 * 257], reference[sizeof pixels];
    fractus_framebuffer fb = {.initialized = 1, .size = {257,257}, .pitch_pixels = 257, .index_pixels = pixels};
    fractus_curve_params p = {.width = 1, .level = 1, .window = {1,-1,1,-1,1},
        .projection = FRACTUS_FLOW_PROJECTION_XZ};
    TEST_ASSERT(fractus_render_hilbert_3d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        pixels[128*257+64] == 31 && pixels[128*257+192] == 255 && pixels[192*257+128] &&
        !pixels[64*257+128], "XZ nearest edges occlude the back of the cube");
    p.projection = FRACTUS_FLOW_PROJECTION_XY;
    TEST_ASSERT(fractus_render_hilbert_3d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        pixels[64*257+128] && !pixels[192*257+128], "XY bridge");
    p.projection = FRACTUS_FLOW_PROJECTION_YZ;
    TEST_ASSERT(fractus_render_hilbert_3d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        pixels[128*257+64] == 255, "YZ front edge");
    p.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
    p.angles[0] = -35.3;
    p.angles[1] = 45;
    p.level = FRACTUS_HILBERT_3D_MAX_LEVEL;
    TEST_ASSERT(fractus_render_hilbert_3d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Hilbert 3D overview");
    memcpy(reference, pixels, sizeof pixels);
    p.level = 3;
    TEST_ASSERT(fractus_render_hilbert_3d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        !memcmp(reference, pixels, sizeof pixels), "Hilbert 3D projected detail limit");
    uint32_t total = 0;
    fractus_render_progress stop = {stop_map, &total};
    TEST_ASSERT(fractus_render_hilbert_3d(&fb, &p, &stop, NULL) == FRACTUS_STATUS_CANCELLED &&
        total == 511, "Cancel spatial curve");
    p.level = FRACTUS_HILBERT_3D_MAX_LEVEL + 1;
    TEST_ASSERT(fractus_render_hilbert_3d(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT, "Hilbert 3D level limit");
    return 1;
}

static int test_gosper(void)
{
    uint8_t pixels[281 * 281], reference[sizeof pixels];
    fractus_framebuffer fb = {.initialized = 1, .size = {281,281}, .pitch_pixels = 281, .index_pixels = pixels};
    fractus_curve_params p = {.width = 1, .level = 1, .window = {1,-2,2,-2,2}};
    TEST_ASSERT(fractus_render_gosper(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Gosper first level");
    TEST_ASSERT(pixels[100*281+70] == 31 && pixels[82*281+120] && pixels[117*281+160] &&
        pixels[134*281+110] && pixels[186*281+100] && pixels[169*281+150] &&
        pixels[152*281+200] && pixels[100*281+210] == 255, "Seven Gosper edges on a triangular grid");
    p.level = 3;
    TEST_ASSERT(fractus_render_gosper(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Gosper reference");
    memcpy(reference, pixels, sizeof pixels);
    p.level = FRACTUS_GOSPER_MAX_LEVEL;
    TEST_ASSERT(fractus_render_gosper(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK &&
        !memcmp(reference, pixels, sizeof pixels), "Gosper preserves gaps at high levels");
    uint32_t total = 0;
    fractus_render_progress stop = {stop_map, &total};
    TEST_ASSERT(fractus_render_gosper(&fb, &p, &stop, NULL) == FRACTUS_STATUS_CANCELLED &&
        total == 343, "Cancel visible Gosper segments");
    p.level++;
    TEST_ASSERT(fractus_render_gosper(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT, "Gosper level limit");
    return 1;
}

static int test_levy_c(void)
{
    uint8_t pixels[201 * 201], reference[sizeof pixels];
    fractus_framebuffer fb = {.initialized = 1, .size = {201,201}, .pitch_pixels = 201, .index_pixels = pixels};
    fractus_curve_params p = {.width = 1, .level = 2, .window = {1,-1.25,1.25,-1.25,1.25}};
    TEST_ASSERT(fractus_render_levy_c(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Levy second level");
    TEST_ASSERT(pixels[180*201+160] == 31 && pixels[180*201+80] && pixels[100*201+80] &&
        pixels[20*201+80] && pixels[20*201+160] == 255 && !pixels[100*201+160],
        "Both folds turn left and the C opens to the right");
    p.window.enabled = 0;
    p.level = 9;
    TEST_ASSERT(fractus_render_levy_c(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Levy reference");
    memcpy(reference, pixels, sizeof pixels);
    p.level = FRACTUS_LEVY_MAX_LEVEL;
    TEST_ASSERT(fractus_render_levy_c(&fb, &p, NULL, NULL) == FRACTUS_STATUS_OK, "Levy overview");
    for (size_t i = 0; i < sizeof pixels; ++i)
        TEST_ASSERT(!!reference[i] == !!pixels[i], "Levy preserves gaps at high levels");
    p.level++;
    TEST_ASSERT(fractus_render_levy_c(&fb, &p, NULL, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT, "Levy level limit");
    return 1;
}

static int test_map_rendering(void)
{
    uint8_t pixels[101 * 105];
    fractus_framebuffer fb = {0};
    fractus_attractor_2d_params p = {1.4, 0.3, 0, 0, 0, 3, 10, 21, {0}, FRACTUS_MAP_HENON, 0, 0, 0, 0, 0, 0, 0};
    fb.initialized = 1;
    fb.size = (fractus_size_u32){101, 101};
    fb.pitch_pixels = 105;
    fb.index_pixels = pixels;
    fractus_attractor_2d_params dj = {.a = 1.4, .b = -2.3, .c = 2.4, .d = -2.1, .iterations = 2,
        .window = {1, -2, 2, -2, 2}, .palette_offset = 10, .palette_span = 21, .kind = FRACTUS_MAP_PETER_DE_JONG};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &dj) == FRACTUS_STATUS_OK, "Peter de Jong render");
    /* (-1,-1) and (-0.31917,-0.17062) */
    TEST_ASSERT(pixels[75 * 105 + 25] == 30 && pixels[54 * 105 + 42] == 30, "Peter de Jong orbit");
    fractus_attractor_2d_params pickover = {.a = -1.7, .b = 1.8, .c = -1.9, .d = -0.4, .iterations = 2,
        .window = {1, -3, 3, -2, 2}, .palette_offset = 10, .palette_span = 21, .kind = FRACTUS_MAP_PICKOVER};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &pickover) == FRACTUS_STATUS_OK, "Pickover render");
    /* (-1.9,-0.4) and (2.52137,-0.02590) */
    TEST_ASSERT(pixels[60 * 105 + 18] == 30 && pixels[51 * 105 + 92] == 30, "Pickover orbit");
    fractus_attractor_2d_params sv = {.kind = FRACTUS_MAP_SVENSSON, .a = 1.4, .b = 1.56, .c = 1.4, .d = -1.6,
        .iterations = 3, .window = {1, -3, 3, -3, 3}, .palette_offset = 10, .palette_span = 21};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &sv) == FRACTUS_STATUS_OK, "Svensson render");
    TEST_ASSERT(pixels[10 * 105 + 50] == 30 && pixels[40 * 105 + 59] == 30 &&
                pixels[23 * 105 + 18] == 30, "Svensson orbit");
    fractus_attractor_2d_params icon = {.kind = FRACTUS_MAP_FIELD_GOLUBITSKY, .a = 1, .b = 1,
        .c = 2, .d = 1, .omega = 0.5, .symmetry = 3, .x0 = 0.5, .y0 = 0.5, .iterations = 1,
        .window = {1, -1.25, 1.25, -1.25, 1.25}, .palette_offset = 10, .palette_span = 21};
    /* z = (1+i)/2 gives Re(z^3) = -1/4 and conjugate(z)^2 = -i/2. */
    TEST_ASSERT(fractus_fractal_render_map(&fb, &icon) == FRACTUS_STATUS_OK &&
                pixels[40 * 105 + 60] == 30, "Field-Golubitsky first point (0.25, 0.25)");
    icon.symmetry = 1;
    TEST_ASSERT(!fractus_map_valid(&icon), "Reject order below two");
    icon.symmetry = 33;
    TEST_ASSERT(!fractus_map_valid(&icon), "Reject order above 32");
    fractus_attractor_2d_params lozi = {.kind = FRACTUS_MAP_LOZI, .a = 1.6, .b = 0.4, .x0 = -0.5,
        .iterations = 2, .window = {1, -2, 2, -2, 2}, .palette_offset = 10, .palette_span = 21};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &lozi) == FRACTUS_STATUS_OK, "Lozi render");
    /* (-0.5, 0) -> (0.2, -0.2) -> (0.48, 0.08) */
    TEST_ASSERT(pixels[55 * 105 + 55] == 10 && pixels[48 * 105 + 62] == 30, "Lozi orbit");
    fractus_attractor_2d_params duffing = {.kind = FRACTUS_MAP_DUFFING, .a = 0.2, .b = 0.3, .c = 1, .d = 1,
        .iterations = 3, .window = {1, -2, 2, -1, 1}, .palette_offset = 10, .palette_span = 21};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &duffing) == FRACTUS_STATUS_OK, "Duffing render");
    /* RK4 reference at 1024 steps per period: (0.95391,0.36917), (-0.08886,0.04410), (1.02029,0.14065). */
    TEST_ASSERT(pixels[32 * 105 + 74] == 30 && pixels[48 * 105 + 48] == 30 &&
                pixels[43 * 105 + 76] == 30, "Duffing Poincare section");
    duffing.burn_in = 1;
    duffing.iterations = 1;
    TEST_ASSERT(fractus_fractal_render_map(&fb, &duffing) == FRACTUS_STATUS_OK &&
                pixels[32 * 105 + 74] == 0 && pixels[48 * 105 + 48] == 30 && pixels[43 * 105 + 76] == 0,
                "Duffing counts periods, not integration steps");
    fractus_duffing_cache *cycle = NULL;
    duffing.burn_in = 0;
    duffing.iterations = 100;
    uint8_t section[sizeof(pixels)];
    TEST_ASSERT(fractus_duffing_render(&fb, &duffing, NULL, NULL, &cycle) == FRACTUS_STATUS_OK && cycle,
                "Cache Duffing section");
    memcpy(section, pixels, sizeof(pixels));
    for (int step = 1; step <= 64; ++step) {
        duffing.phase_deg = step * (360.0 / 64);
        TEST_ASSERT(fractus_duffing_render(&fb, &duffing, NULL, NULL, &cycle) == FRACTUS_STATUS_OK,
                    "Advance Duffing section");
        if (step == 16) {
            uint8_t quarter[sizeof(pixels)];
            memcpy(quarter, pixels, sizeof(pixels));
            TEST_ASSERT(memcmp(quarter, section, sizeof(pixels)) != 0, "Phase changes section");
            TEST_ASSERT(fractus_fractal_render_map(&fb, &duffing) == FRACTUS_STATUS_OK &&
                        !memcmp(quarter, pixels, sizeof(pixels)), "Cached and static quarter cycle agree");
        }
    }
    TEST_ASSERT(!memcmp(section, pixels, sizeof(pixels)), "360 degrees equals zero");
    fractus_duffing_cache_clear(&cycle);
    duffing.continuous = 1;
    duffing.iterations = 64;
    TEST_ASSERT(fractus_fractal_render_map(&fb, &duffing) == FRACTUS_STATUS_OK &&
                pixels[50 * 105 + 50] && pixels[32 * 105 + 74], "Continuous trajectory spans a period");
    duffing.phase_deg = 361;
    TEST_ASSERT(!fractus_map_valid(&duffing), "Reject out-of-range phase");
    duffing.phase_deg = 0;
    duffing.c = 0;
    TEST_ASSERT(!fractus_map_valid(&duffing), "Duffing needs a positive frequency");
    fractus_attractor_2d_params tb = {.kind = FRACTUS_MAP_TINKERBELL, .a = 0.9, .b = -0.6013, .c = 2, .d = 0.5,
        .x0 = -0.72, .y0 = -0.64, .iterations = 2, .window = {1, -1, 1, -1, 1}, .palette_offset = 10, .palette_span = 21};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &tb) == FRACTUS_STATUS_OK, "Tinkerbell render");
    /* (-0.154368, -0.8384) and (-0.313886, -0.469092) */
    TEST_ASSERT(pixels[92 * 105 + 42] == 30 && pixels[73 * 105 + 34] == 30, "Tinkerbell orbit");
    tb.a = 5;
    tb.iterations = 1000;
    TEST_ASSERT(!fractus_map_valid(&tb), "Divergent Tinkerbell orbit");
    fractus_attractor_2d_params gm = {0.008, 0.05, 1, 1, 0, 2, 10, 21, {1, 0, 4, -2, 2}, FRACTUS_MAP_GUMOWSKI_MIRA, -0.496, 0, 0, 0, 0, 0, 0};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &gm) == FRACTUS_STATUS_OK, "Gumowski-Mira render");
    /* (2.0076, 0.40145), (1.80609, -0.61344) */
    TEST_ASSERT(pixels[40 * 105 + 50] == 30 && pixels[65 * 105 + 45] == 10, "Gumowski-Mira orbit");
    fractus_attractor_2d_params ikeda = {0.9, 0.4, 0, 0, 0, 2, 10, 21, {1, -2, 2, -2, 2}, FRACTUS_MAP_IKEDA, 0, 0, 0, 0, 0, 0, 0};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &ikeda) == FRACTUS_STATUS_OK, "Ikeda render");
    /* First two iterates from the origin: (1,0) and (0.2288,-0.4640). */
    TEST_ASSERT(pixels[50 * 105 + 75] == 30 && pixels[62 * 105 + 56] == 10, "Ikeda orbit");
    ikeda.a = 1.01;
    TEST_ASSERT(!fractus_map_valid(&ikeda), "Reject invalid Ikeda contraction");
    memset(pixels, 99, sizeof(pixels));
    TEST_ASSERT(fractus_fractal_render_map(&fb, &p) == FRACTUS_STATUS_OK, "Henon render");
    /* (1, 0), (-0.4, 0.3), (1.076, -0.12) in a 90 pixel span. */
    TEST_ASSERT(pixels[55 * 105 + 90] == 29 && pixels[37 * 105 + 5] == 10 &&
                pixels[63 * 105 + 95] == 30, "Henon orbit and orientation");
    int count = 0;
    for (int y = 0; y < 101; ++y) {
        TEST_ASSERT(pixels[y * 105 + 101] == 99, "Pitch padding");
        for (int x = 0; x < 101; ++x) count += pixels[y * 105 + x] != 0;
    }
    TEST_ASSERT(count == 3 && fb.pixels_dirty, "Plot discrete points");
    p.window = (fractus_attractor_window){1, 0.5, 1.5, -0.05, 0.15};
    TEST_ASSERT(fractus_fractal_render_map(&fb, &p) == FRACTUS_STATUS_OK &&
                pixels[75 * 105 + 50] == 29, "Manual range maps positive Y upwards");
    count = 0;
    for (int y = 0; y < 101; ++y)
        for (int x = 0; x < 101; ++x) count += pixels[y * 105 + x] != 0;
    TEST_ASSERT(count == 1, "Clip points outside the selected window");
    p.window.xmin = p.window.xmax;
    TEST_ASSERT(!fractus_map_valid(&p), "Reject zero width");
    p.window.enabled = 0;
    p.burn_in = 1000;
    p.iterations = 100000;
    TEST_ASSERT(fractus_fractal_render_map(&fb, &p) == FRACTUS_STATUS_OK, "Classic Henon");
    uint32_t blocks = 0;
    fractus_render_progress progress = {stop_map, &blocks};
    p.iterations = FRACTUS_MAP_MAX_STEPS;
    TEST_ASSERT(fractus_fractal_render_map_progress(&fb, &p, &progress, NULL) == FRACTUS_STATUS_CANCELLED,
                "Cancel trillion-point Henon");
    TEST_ASSERT(blocks == 30517579u, "64-bit progress across both passes");
    ++p.iterations;
    TEST_ASSERT(!fractus_map_valid(&p), "Reject counts above 10^12");
    p.iterations = 100;
    p.a = p.b = 0;
    TEST_ASSERT(fractus_fractal_render_map(&fb, &p) == FRACTUS_STATUS_OK &&
                pixels[50 * 105 + 50] == 20, "Center fixed point");
    p.a = -2;
    TEST_ASSERT(fractus_fractal_render_map(&fb, &p) == FRACTUS_STATUS_INVALID_ARGUMENT &&
                pixels[50 * 105 + 50] == 20, "Preserve drawing on divergence");
    p.a = NAN;
    TEST_ASSERT(!fractus_map_valid(&p), "Reject NaN");
    p.a = 1.4;
    p.b = INFINITY;
    TEST_ASSERT(!fractus_map_valid(&p), "Reject infinity");
    p.b = 0.3;
    p.iterations = 0;
    TEST_ASSERT(!fractus_map_valid(&p), "Reject zero points");
    return 1;
}

static int test_lorenz_rendering(void)
{
    fractus_framebuffer fb;
    fractus_size_u32 size = {80, 60};
    fractus_attractor_3d_params params;
    uint32_t i;
    int has_non_zero_pixel = 0;

    TEST_ASSERT(fractus_framebuffer_init(&fb, size) == FRACTUS_STATUS_OK, "Framebuffer init failed");

    params = (fractus_attractor_3d_params){
        10.0, 28.0, 8.0 / 3.0, 0.01,
        1000u, FRACTUS_FLOW_PROJECTION_XZ,
        35.0, 45.0, 0.0,
        FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN, {0}, FRACTUS_FLOW_LORENZ, 0, 0, 0
    };

    TEST_ASSERT(fractus_fractal_render_flow(&fb, &params) == FRACTUS_STATUS_OK, "Lorenz XZ rendering failed");
    params.projection = FRACTUS_FLOW_PROJECTION_XY;
    TEST_ASSERT(fractus_fractal_render_flow(&fb, &params) == FRACTUS_STATUS_OK, "Lorenz XY rendering failed");
    params.projection = FRACTUS_FLOW_PROJECTION_YZ;
    TEST_ASSERT(fractus_fractal_render_flow(&fb, &params) == FRACTUS_STATUS_OK, "Lorenz YZ rendering failed");
    params.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
    TEST_ASSERT(fractus_fractal_render_flow(&fb, &params) == FRACTUS_STATUS_OK, "Lorenz 3D rendering failed");

    for (i = 0; i < (uint32_t)(fb.size.height * fb.pitch_pixels); ++i) {
        if (fb.index_pixels[i] != 0u) {
            has_non_zero_pixel = 1;
            break;
        }
    }
    TEST_ASSERT(has_non_zero_pixel == 1, "Lorenz rendering should plot palette indices");

    for (int projection = 0; projection <= FRACTUS_FLOW_PROJECTION_CUSTOM; ++projection) {
        fractus_attractor_window visible = {0};
        params.projection = (fractus_flow_projection)projection;
        params.window.enabled = 0;
        TEST_ASSERT(fractus_fractal_render_flow_view(&fb, &params, &visible) == FRACTUS_STATUS_OK &&
                    fractus_attractor_window_valid(&visible), "Automatic Lorenz bounds");
        uint8_t original[80 * 60];
        memcpy(original, fb.index_pixels, sizeof(original));
        params.window = visible;
        TEST_ASSERT(fractus_fractal_render_flow(&fb, &params) == FRACTUS_STATUS_OK &&
                    !memcmp(original, fb.index_pixels, sizeof(original)), "Reproduce automatic view");
        params.window = (fractus_attractor_window){1, 200, 200.0000001, 300, 300.0000001};
        TEST_ASSERT(fractus_fractal_render_flow(&fb, &params) == FRACTUS_STATUS_OK, "Deep Lorenz zoom");
        for (i = 0; i < fb.size.height * fb.pitch_pixels; ++i) {
            TEST_ASSERT(fb.index_pixels[i] == 0, "Off-screen segments must be clipped");
        }
    }
    params.window.ymax = params.window.ymin;
    TEST_ASSERT(fractus_fractal_render_flow(&fb, &params) == FRACTUS_STATUS_INVALID_ARGUMENT, "Invalid limits");

    /* Invalid arguments checks */
    TEST_ASSERT(fractus_fractal_render_flow(NULL, &params) == FRACTUS_STATUS_INVALID_ARGUMENT, "Null framebuffer check failed");
    TEST_ASSERT(fractus_fractal_render_flow(&fb, NULL) == FRACTUS_STATUS_INVALID_ARGUMENT, "Null params check failed");

    fractus_framebuffer_shutdown(&fb);
    return 1;
}

static int test_dadras_rendering(void)
{
    uint8_t pixels[201 * 121] = {0};
    fractus_framebuffer fb = {.initialized = 1, .size = {201, 121}, .pitch_pixels = 201, .index_pixels = pixels};
    fractus_attractor_3d_params p = {
        .kind = FRACTUS_FLOW_DADRAS, .sigma = 3, .rho = 2.7, .beta = 1.7, .d = 2, .e = 9,
        .dt = 0.005, .iterations = 30000, .projection = FRACTUS_FLOW_PROJECTION_XZ,
        .palette_offset = 1, .palette_span = 255
    };
    TEST_ASSERT(fractus_fractal_render_flow_view(&fb, &p, NULL) == FRACTUS_STATUS_OK, "Dadras XZ");
    int left = 0, right = 0;
    for (int y = 0; y < 121; ++y)
        for (int x = 0; x < 201; ++x)
            if (pixels[y * 201 + x]) {
                left += x < 80;
                right += x > 120;
            }
    TEST_ASSERT(left > 50 && right > 50, "Expected both Dadras wings");
    return 0;
}

static int test_duffing_3d_rendering(void)
{
    uint8_t pixels[101 * 105] = {0}, original[sizeof pixels];
    fractus_framebuffer fb = {.initialized=1, .size={101,101}, .pitch_pixels=105, .index_pixels=pixels};
    fractus_flow_cache cache = {0};
    fractus_attractor_3d_params p = {
        .kind=FRACTUS_FLOW_DUFFING, .sigma=0.2, .rho=0.3, .beta=1, .d=1, .e=359,
        .dt=0.025, .iterations=2, .projection=FRACTUS_FLOW_PROJECTION_XY,
        .palette_offset=1, .palette_span=255, .window={1,-5,5,-5,5}
    };
    TEST_ASSERT(fractus_flow_render_cached(&fb, &p, NULL, &cache) == FRACTUS_STATUS_OK, "Duffing phase wrap");
    int count = 0;
    for (int y = 0; y < 101; ++y)
        for (int x = 0; x < 101; ++x)
            if (pixels[y * 105 + x]) {
                TEST_ASSERT(x > 50 && y >= 48 && y <= 52, "Discontinuous Duffing phase");
                ++count;
            }
    TEST_ASSERT(count && cache.initial_state[2] == 359, "Missing Duffing start");
    p.iterations = 5000;
    p.e = 0;
    TEST_ASSERT(fractus_flow_render_cached(&fb, &p, NULL, &cache) == FRACTUS_STATUS_OK, "Duffing zero");
    memcpy(original, pixels, sizeof pixels);
    p.e = 360;
    TEST_ASSERT(fractus_flow_render_cached(&fb, &p, NULL, &cache) == FRACTUS_STATUS_OK &&
        !memcmp(original, pixels, sizeof pixels), "Duffing full turn");
    struct fractus_flow_sample *samples = cache.samples;
    p.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
    p.rot_x = 30;
    TEST_ASSERT(fractus_flow_render_cached(&fb, &p, NULL, &cache) == FRACTUS_STATUS_OK &&
        samples && cache.samples == samples && memcmp(original, pixels, sizeof pixels), "Duffing rotation");
    p.e = 361;
    TEST_ASSERT(fractus_flow_render_cached(&fb, &p, NULL, &cache) == FRACTUS_STATUS_INVALID_ARGUMENT, "Duffing phase limit");
    fractus_flow_cache_clear(&cache);
    return 0;
}

static int test_plane_point_and_zoom(void)
{
    double real_part = 0.0;
    double imag_part = 0.0;

    TEST_ASSERT(
        fractus_plane_point_from_pixel(-2.4, 1.2, -1.2, 1.2, 3u, 3u, 0u, 0u, &real_part, &imag_part),
        "Origin pixel should map");
    TEST_ASSERT(fabs(real_part - (-2.4)) < 1e-12, "Origin real mismatch");
    TEST_ASSERT(fabs(imag_part - 1.2) < 1e-12, "Origin imag mismatch");

    TEST_ASSERT(
        fractus_plane_point_from_pixel(-2.4, 1.2, -1.2, 1.2, 3u, 3u, 2u, 2u, &real_part, &imag_part),
        "Far pixel should map");
    TEST_ASSERT(fabs(real_part - 1.2) < 1e-12, "Far real mismatch");
    TEST_ASSERT(fabs(imag_part - (-1.2)) < 1e-12, "Far imag mismatch");

    TEST_ASSERT(
        fractus_plane_point_from_pixel(-2.4, 1.2, -1.2, 1.2, 3u, 3u, 1u, 1u, &real_part, &imag_part),
        "Center pixel should map");
    TEST_ASSERT(fabs(real_part - (-0.6)) < 1e-12, "Center real mismatch");
    TEST_ASSERT(fabs(imag_part - 0.0) < 1e-12, "Center imag mismatch");

    TEST_ASSERT(!fractus_plane_point_from_pixel(-2.4, 1.2, -1.2, 1.2, 3u, 3u, 3u, 0u, &real_part, &imag_part),
        "Pixel outside the image should fail");
    TEST_ASSERT(fabs(fractus_plane_zoom_level(FRACTUS_PLANE_MANDELBROT_REFERENCE_SPAN, 1.8) - 2.0) < 1e-12,
        "Zoom should be the reference span divided by the current span");
    TEST_ASSERT(fractus_plane_zoom_level(0.0, 1.0) == 0.0, "Zero reference span should not zoom");

    {
        double xmin = -2.4;
        double xmax = 1.2;
        double ymin = -1.2;
        double ymax = 1.2;

        TEST_ASSERT(fractus_plane_pan(&xmin, &xmax, &ymin, &ymax, 3u, 3u, 1, 1, 2, 1), "Pan should move the plane");
        TEST_ASSERT(fabs(xmin - (-4.2)) < 1e-12, "Pan real minimum mismatch");
        TEST_ASSERT(fabs(xmax - (-0.6)) < 1e-12, "Pan real maximum mismatch");
        TEST_ASSERT(
            fractus_plane_point_from_pixel(xmin, xmax, ymin, ymax, 3u, 3u, 2u, 1u, &real_part, &imag_part),
            "Panned pixel should map");
        TEST_ASSERT(fabs(real_part - (-0.6)) < 1e-12, "Pan should keep the grabbed point under the cursor");
        TEST_ASSERT(fabs(imag_part - 0.0) < 1e-12, "Pan should keep the grabbed imag under the cursor");
        TEST_ASSERT(!fractus_plane_pan(&xmin, &xmax, &ymin, &ymax, 3u, 3u, 2, 1, 2, 1), "A zero pan should not change the plane");

        xmin = -2.4;
        xmax = 1.2;
        ymin = -1.2;
        ymax = 1.2;
        TEST_ASSERT(fractus_plane_zoom_at_pixel(&xmin, &xmax, &ymin, &ymax, 3u, 3u, 1u, 1u, 1.0),
            "Wheel zoom should shrink the window");
        TEST_ASSERT(fabs((xmax - xmin) - (3.6 / FRACTUS_PLANE_WHEEL_ZOOM_STEP)) < 1e-12, "Zoomed real span mismatch");
        TEST_ASSERT(fabs((ymax - ymin) - (2.4 / FRACTUS_PLANE_WHEEL_ZOOM_STEP)) < 1e-12, "Zoomed imag span mismatch");
        TEST_ASSERT(
            fractus_plane_point_from_pixel(xmin, xmax, ymin, ymax, 3u, 3u, 1u, 1u, &real_part, &imag_part),
            "Zoomed center should map");
        TEST_ASSERT(fabs(real_part - (-0.6)) < 1e-12, "Zoom should keep the cursor's real coordinate");
        TEST_ASSERT(fabs(imag_part - 0.0) < 1e-12, "Zoom should keep the cursor's imag coordinate");
        TEST_ASSERT(fractus_plane_zoom_at_pixel(&xmin, &xmax, &ymin, &ymax, 3u, 3u, 1u, 1u, -1.0),
            "Wheel zoom out should restore the span");
        TEST_ASSERT(fabs(xmin - (-2.4)) < 1e-9, "Zoom out real minimum mismatch");
        TEST_ASSERT(fabs(xmax - 1.2) < 1e-9, "Zoom out real maximum mismatch");
        TEST_ASSERT(fabs(ymin - (-1.2)) < 1e-9, "Zoom out imag minimum mismatch");
        TEST_ASSERT(fabs(ymax - 1.2) < 1e-9, "Zoom out imag maximum mismatch");

        {
            fractus_hp_window centered = {0};
            fractus_hp mid_x;
            fractus_hp mid_y;
            fractus_hp_window_adopt_doubles(&centered, -2.4, 1.2, -1.2, 1.2);
            mid_x = fractus_hp_div_double(fractus_hp_add(centered.xmin, centered.xmax), 2.0);
            mid_y = fractus_hp_div_double(fractus_hp_add(centered.ymin, centered.ymax), 2.0);
            TEST_ASSERT(fractus_hp_plane_zoom_centered(&centered, 1920u, 1080u, 3.0),
                "Centered wheel zoom should shrink an even frame");
            TEST_ASSERT(
                fabs(fractus_hp_to_double(fractus_hp_sub(
                    fractus_hp_div_double(fractus_hp_add(centered.xmax, centered.xmin), 2.0),
                    mid_x))) < 1e-12,
                "Centered zoom should keep the real midpoint");
            TEST_ASSERT(
                fabs(fractus_hp_to_double(fractus_hp_sub(
                    fractus_hp_div_double(fractus_hp_add(centered.ymax, centered.ymin), 2.0),
                    mid_y))) < 1e-12,
                "Centered zoom should keep the imag midpoint");
            TEST_ASSERT(
                fabs(fractus_hp_to_double(fractus_hp_sub(centered.xmax, centered.xmin)) -
                    (3.6 / (FRACTUS_PLANE_WHEEL_ZOOM_STEP * FRACTUS_PLANE_WHEEL_ZOOM_STEP * FRACTUS_PLANE_WHEEL_ZOOM_STEP))) < 1e-12,
                "Centered zoom real span mismatch");
        }
    }

    return 1;
}

static int test_extended_precision(void)
{
    double tiny = 1e-20;
    fractus_hp sum = fractus_hp_add(fractus_hp_from_double(1.0), fractus_hp_from_double(tiny));
    fractus_hp diff = fractus_hp_sub(sum, fractus_hp_from_double(1.0));
    fractus_hp_window normal = {0};
    fractus_hp_window deep = {0};
    fractus_hp_window zoomed = {0};
    fractus_hp c0;
    fractus_hp c1;
    fractus_hp i0;
    fractus_hp i1;
    fractus_framebuffer fb;
    fractus_size_u32 size = {8u, 8u};
    int i;
    uint32_t pixel;
    int escaped = 0;

    TEST_ASSERT((1.0 + tiny) - 1.0 == 0.0, "Double addition loses 1e-20");
    TEST_ASSERT(fabs(fractus_hp_to_double(diff) - tiny) <= tiny * 1e-6, "Extended addition keeps 1e-20");

    fractus_hp_window_adopt_doubles(&normal, -2.4, 1.2, -1.2, 1.2);
    TEST_ASSERT(!fractus_hp_window_needs_extended(&normal, 80u, 60u), "A normal window stays on double");
    TEST_ASSERT(fractus_hp_plane_pan(&normal, 3u, 3u, 1, 1, 2, 1), "Extended pan should move the plane");
    TEST_ASSERT(fabs(normal.xmin.hi - (-4.2)) < 1e-12, "Extended pan real minimum mismatch");
    TEST_ASSERT(fabs(normal.xmax.hi - (-0.6)) < 1e-12, "Extended pan real maximum mismatch");

    fractus_hp_window_adopt_doubles(&normal, -2.4, 1.2, -1.2, 1.2);
    TEST_ASSERT(fractus_hp_plane_zoom_at_pixel(&normal, 3u, 3u, 1u, 1u, 1.0), "Extended zoom should shrink the window");
    TEST_ASSERT(
        fabs(fractus_hp_to_double(fractus_hp_sub(normal.xmax, normal.xmin)) - (3.6 / FRACTUS_PLANE_WHEEL_ZOOM_STEP)) < 1e-12,
        "Extended zoom real span mismatch");
    TEST_ASSERT(fractus_hp_plane_pixel(&normal, 3u, 3u, 1u, 1u, &c0, &i0), "Zoomed extended center should map");
    TEST_ASSERT(fabs(fractus_hp_to_double(c0) - (-0.6)) < 1e-12, "Extended zoom should keep the cursor real coordinate");
    TEST_ASSERT(fabs(fractus_hp_to_double(i0) - 0.0) < 1e-12, "Extended zoom should keep the cursor imag coordinate");

    {
        double xmin = 0.0;
        double xmax = FRACTUS_PLANE_MIN_SPAN;
        double ymin = 0.0;
        double ymax = FRACTUS_PLANE_MIN_SPAN;
        fractus_hp_window past_floor = {0};
        TEST_ASSERT(!fractus_plane_zoom_at_pixel(&xmin, &xmax, &ymin, &ymax, 3u, 3u, 1u, 1u, 1.0),
            "Double zoom stops at its span floor");
        fractus_hp_window_adopt_doubles(&past_floor, 0.0, FRACTUS_PLANE_MIN_SPAN, 0.0, FRACTUS_PLANE_MIN_SPAN);
        TEST_ASSERT(fractus_hp_plane_zoom_at_pixel(&past_floor, 3u, 3u, 1u, 1u, 1.0),
            "Extended zoom continues past the double floor");
        TEST_ASSERT(
            fractus_hp_to_double(fractus_hp_sub(past_floor.xmax, past_floor.xmin)) < FRACTUS_PLANE_MIN_SPAN,
            "Extended zoom should pass the double floor");
    }

    deep.xmin = fractus_hp_from_double(0.25);
    deep.xmax = fractus_hp_add(deep.xmin, fractus_hp_from_double(1e-18));
    deep.ymin = fractus_hp_from_double(0.0);
    deep.ymax = fractus_hp_add(deep.ymin, fractus_hp_from_double(1e-18));
    deep.valid = 1;
    TEST_ASSERT(deep.xmin.hi == deep.xmax.hi, "Double cannot separate a 1e-18 window");
    TEST_ASSERT((deep.xmax.hi - deep.xmin.hi) == 0.0, "The double step collapses");
    TEST_ASSERT(fractus_hp_window_needs_extended(&deep, 3u, 3u), "A 1e-18 window needs extended precision");
    TEST_ASSERT(fractus_hp_plane_pixel(&deep, 3u, 3u, 0u, 0u, &c0, &i0), "Deep pixel 0 should map");
    TEST_ASSERT(fractus_hp_plane_pixel(&deep, 3u, 3u, 1u, 0u, &c1, &i1), "Deep pixel 1 should map");
    TEST_ASSERT(
        fabs(fractus_hp_to_double(fractus_hp_sub(c1, c0)) - (1e-18 / 2.0)) / (1e-18 / 2.0) < 1e-8,
        "Adjacent deep pixels keep distinct coordinates");

    fractus_hp_window_adopt_doubles(&zoomed, -2.4, 1.2, -1.2, 1.2);
    for (i = 0; i < 40; ++i) {
        if (!fractus_hp_plane_zoom_at_pixel(&zoomed, 3u, 3u, 1u, 1u, 16.0)) {
            break;
        }
    }
    TEST_ASSERT(
        fractus_hp_to_double(fractus_hp_sub(zoomed.xmax, zoomed.xmin)) < 1e-16,
        "Repeated wheel zoom passes the double resolution limit");
    TEST_ASSERT(fractus_hp_window_needs_extended(&zoomed, 3u, 3u), "A deep zoom uses extended precision");
    TEST_ASSERT(fractus_hp_plane_pixel(&zoomed, 3u, 3u, 0u, 1u, &c0, &i0), "Deep zoom pixel 0 should map");
    TEST_ASSERT(fractus_hp_plane_pixel(&zoomed, 3u, 3u, 1u, 1u, &c1, &i1), "Deep zoom pixel 1 should map");
    TEST_ASSERT(fractus_hp_to_double(fractus_hp_sub(c1, c0)) != 0.0, "Adjacent pixels stay distinct after deep zoom");

    TEST_ASSERT(fractus_framebuffer_init(&fb, size) == FRACTUS_STATUS_OK, "Framebuffer init failed");
    {
        fractus_mandelbrot_params mandel = {
            1.0, 1.0, 1.0, 1.0,
            24u, 4.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
            FRACTUS_MANDELBROT_COLOR_ESCAPE,
            FRACTUS_HP_WINDOW_ZERO
        };
        fractus_mandelbrot_dem_params mandel_dem = {
            1.0, 1.0, 1.0, 1.0,
            24u, 4.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
            FRACTUS_MANDELBROT_DEM_COLOR_BOUNDARY,
            FRACTUS_HP_WINDOW_ZERO
        };
        fractus_julia_params julia = {
            1.0, 1.0, 1.0, 1.0,
            -0.7, 0.27015,
            24u, 4.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
            FRACTUS_JULIA_COLOR_ESCAPE,
            FRACTUS_HP_WINDOW_ZERO
        };
        fractus_julia_dem_params julia_dem = {
            1.0, 1.0, 1.0, 1.0,
            -0.7, 0.27015,
            24u, 4.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
            FRACTUS_JULIA_DEM_COLOR_BOUNDARY,
            FRACTUS_HP_WINDOW_ZERO
        };
        fractus_biomorph_params biomorph = {
            1.0, 1.0, 1.0, 1.0,
            0.0, 0.0,
            16u, 100.0, 1.0,
            0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
            FRACTUS_BIOMORPH_EQ_Z2,
            FRACTUS_BIOMORPH_TRAP_RE_OR_IM,
            FRACTUS_HP_WINDOW_ZERO
        };
        fractus_hp_window window = {0};
        window.xmin = fractus_hp_from_double(1.0);
        window.xmax = fractus_hp_add(window.xmin, fractus_hp_from_double(1e-18));
        window.ymin = fractus_hp_from_double(1.0);
        window.ymax = fractus_hp_add(window.ymin, fractus_hp_from_double(1e-18));
        window.valid = 1;
        mandel.precise = window;
        mandel_dem.precise = window;
        julia.precise = window;
        julia_dem.precise = window;
        biomorph.precise = window;
        TEST_ASSERT(fractus_fractal_render_mandelbrot(&fb, &mandel) == FRACTUS_STATUS_OK, "Deep Mandelbrot render failed");
        for (pixel = 0u; pixel < (uint32_t)(fb.size.height * fb.pitch_pixels); ++pixel) {
            if (fb.index_pixels[pixel] != mandel.inside_color_index) {
                escaped = 1;
                break;
            }
        }
        TEST_ASSERT(escaped == 1, "Deep Mandelbrot should escape outside the set");
        TEST_ASSERT(fractus_fractal_render_mandelbrot_dem(&fb, &mandel_dem) == FRACTUS_STATUS_OK, "Deep Mandelbrot DEM render failed");
        TEST_ASSERT(fractus_fractal_render_julia(&fb, &julia) == FRACTUS_STATUS_OK, "Deep Julia render failed");
        TEST_ASSERT(fractus_fractal_render_julia_dem(&fb, &julia_dem) == FRACTUS_STATUS_OK, "Deep Julia DEM render failed");
        TEST_ASSERT(fractus_fractal_render_biomorph(&fb, &biomorph) == FRACTUS_STATUS_OK, "Deep biomorph render failed");
    }
    fractus_framebuffer_shutdown(&fb);
    return 1;
}

static int test_progress_continue(void *user, uint32_t rows_done, uint32_t rows_total)
{
    (void)user;
    (void)rows_done;
    (void)rows_total;
    return 0;
}

static int test_progress_stop_after_first_band(void *user, uint32_t rows_done, uint32_t rows_total)
{
    uint32_t *rows = (uint32_t *)user;

    (void)rows_total;
    if (rows != NULL) {
        *rows = rows_done;
    }
    return 1;
}

static int test_render_progress_stop(void)
{
    fractus_framebuffer fb;
    fractus_size_u32 size = {32u, 96u};
    fractus_mandelbrot_params params;
    fractus_render_progress progress;
    uint32_t rows_done = 0u;

    TEST_ASSERT(fractus_framebuffer_init(&fb, size) == FRACTUS_STATUS_OK, "Framebuffer init failed");
    params = (fractus_mandelbrot_params){
        -2.0, 0.5, -1.25, 1.25,
        8u, 4.0, 0u, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN,
        FRACTUS_MANDELBROT_COLOR_ESCAPE,
        FRACTUS_HP_WINDOW_ZERO
    };

    progress.report = test_progress_continue;
    progress.user = NULL;
    TEST_ASSERT(
        fractus_fractal_render_mandelbrot_with_progress(&fb, &params, &progress) == FRACTUS_STATUS_OK,
        "Progress callback that continues should finish");

    fractus_framebuffer_shutdown(&fb);
    TEST_ASSERT(fractus_framebuffer_init(&fb, size) == FRACTUS_STATUS_OK, "Framebuffer reinit failed");
    progress.report = test_progress_stop_after_first_band;
    progress.user = &rows_done;
    TEST_ASSERT(
        fractus_fractal_render_mandelbrot_with_progress(&fb, &params, &progress) == FRACTUS_STATUS_CANCELLED,
        "Progress callback that stops should cancel before the next band");
    TEST_ASSERT(rows_done > 0u && rows_done <= fb.size.height, "Stop callback should report the finished band");
    if (rows_done < fb.size.height) {
        uint32_t y;
        int clear = 1;

        for (y = rows_done; y < fb.size.height; ++y) {
            uint32_t x;

            for (x = 0u; x < fb.size.width; ++x) {
                if (fb.index_pixels[(size_t)y * fb.pitch_pixels + x] != 0u) {
                    clear = 0;
                }
            }
        }
        TEST_ASSERT(clear, "Rows after the stopped band should stay clear");
    }

    fractus_framebuffer_shutdown(&fb);
    return 1;
}

static int test_plasma_circular_progress(void)
{
    fractus_framebuffer plain;
    fractus_framebuffer reported;
    fractus_size_u32 size = {48u, 96u};
    fractus_plasma_circular_params params;
    fractus_render_progress progress;
    uint32_t rows_done = 0u;
    uint32_t pixel;
    uint32_t pixel_count;

    params = (fractus_plasma_circular_params){
        7331u, 12, 40, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN
    };
    TEST_ASSERT(fractus_framebuffer_init(&plain, size) == FRACTUS_STATUS_OK, "Plain framebuffer init failed");
    TEST_ASSERT(fractus_framebuffer_init(&reported, size) == FRACTUS_STATUS_OK, "Reported framebuffer init failed");
    TEST_ASSERT(fractus_fractal_render_plasma_circular(&plain, &params) == FRACTUS_STATUS_OK, "Plain circular render failed");
    progress.report = test_progress_continue;
    progress.user = NULL;
    TEST_ASSERT(
        fractus_fractal_render_plasma_circular_with_progress(&reported, &params, &progress) == FRACTUS_STATUS_OK,
        "Circular progress that continues should finish");
    pixel_count = size.height * reported.pitch_pixels;
    for (pixel = 0u; pixel < pixel_count; ++pixel) {
        TEST_ASSERT_EQUAL_INT(plain.index_pixels[pixel], reported.index_pixels[pixel], "Progress bands changed a circular pixel");
    }

    memset(reported.index_pixels, 9, (size_t)pixel_count);
    progress.report = test_progress_stop_after_first_band;
    progress.user = &rows_done;
    TEST_ASSERT(
        fractus_fractal_render_plasma_circular_with_progress(&reported, &params, &progress) == FRACTUS_STATUS_CANCELLED,
        "Circular progress that stops should cancel");
    TEST_ASSERT(rows_done > 0u && rows_done <= size.height, "Circular stop should report the finished band");
    for (pixel = 0u; pixel < pixel_count; ++pixel) {
        TEST_ASSERT_EQUAL_INT(9, reported.index_pixels[pixel], "Cancelled circular render should leave pixels untouched");
    }

    fractus_framebuffer_shutdown(&plain);
    /* Fewer rows than the reporting interval must still allow cancellation. */
    fractus_framebuffer_shutdown(&reported);
    size.height = 3u;
    rows_done = 0u;
    TEST_ASSERT(fractus_framebuffer_init(&reported, size) == FRACTUS_STATUS_OK, "Small framebuffer init failed");
    TEST_ASSERT(
        fractus_fractal_render_plasma_circular_with_progress(&reported, &params, &progress) == FRACTUS_STATUS_CANCELLED,
        "Small circular render skipped cancellation");
    TEST_ASSERT(rows_done == size.height, "Small circular render missed the final progress report");

    fractus_framebuffer_shutdown(&reported);
    return 1;
}

static int test_hp_format(void)
{
    char text[64];
    char rounded[64];
    fractus_hp tail = fractus_hp_add(fractus_hp_from_double(1.0), fractus_hp_from_double(1e-18));

    TEST_ASSERT(fractus_hp_format(fractus_hp_from_double(0.0), 6, text, sizeof(text)) == 0, "Zero format failed");
    TEST_ASSERT(strcmp(text, "0") == 0, "Zero should print 0");
    TEST_ASSERT(fractus_hp_format(fractus_hp_from_double(-1.25), 3, text, sizeof(text)) == 0, "Negative format failed");
    TEST_ASSERT(strcmp(text, "-1.25") == 0, "-1.25 format mismatch");
    TEST_ASSERT(
        fractus_hp_format(fractus_hp_from_double(fractus_hp_to_double(tail)), 20, rounded, sizeof(rounded)) == 0,
        "Rounded tail format failed");
    TEST_ASSERT(fractus_hp_format(tail, 20, text, sizeof(text)) == 0, "Extended tail format failed");
    TEST_ASSERT(strcmp(text, rounded) != 0, "Extended format should keep the low word");
    TEST_ASSERT(strncmp(text, "1.000000000000000", 17) == 0, "Extended format should still read as 1");
    TEST_ASSERT(fractus_hp_format(fractus_hp_from_double(1.25e-8), 3, text, sizeof(text)) == 0, "Scientific format failed");
    TEST_ASSERT(strcmp(text, "1.25e-8") == 0, "Scientific 1.25e-8 mismatch");
    return 1;
}

static int test_precision_paths_match(void)
{
    TEST_ASSERT(fractus_mandelbrot_precision_paths_match(), "Mandelbrot double and extended images diverge");
    TEST_ASSERT(fractus_julia_precision_paths_match(), "Julia double and extended images diverge");
    TEST_ASSERT(fractus_biomorph_precision_paths_match(), "Biomorph double and extended images diverge");
    return 1;
}

static int test_julia_paths(void)
{
    fractus_julia_animation a = {0};
    double x, y;
    a.values[FRACTUS_END_REAL] = FRACTUS_ANIMATION_SCALE;
    TEST_ASSERT(fractus_julia_sample_path(FRACTUS_JULIA_LINEAR, &a, 3, 4, &x, &y) == FRACTUS_STATUS_OK
                && x == 1.0 && y == 0.0, "Linear endpoint");
    a.repeat = 1;
    a.values[FRACTUS_CIRCLE_RADIUS] = FRACTUS_ANIMATION_SCALE;
    TEST_ASSERT(fractus_julia_sample_path(FRACTUS_JULIA_CIRCULAR, &a, 1, 4, &x, &y) == FRACTUS_STATUS_OK
                && fabs(x) < 1e-12 && fabs(y - 1.0) < 1e-12, "Circular quarter turn");
    a.reverse = 1;
    a.values[FRACTUS_RADIUS_X] = FRACTUS_ANIMATION_SCALE;
    a.values[FRACTUS_RADIUS_Y] = 2 * FRACTUS_ANIMATION_SCALE;
    TEST_ASSERT(fractus_julia_sample_path(FRACTUS_JULIA_ELLIPTICAL, &a, 1, 4, &x, &y) == FRACTUS_STATUS_OK
                && fabs(x) < 1e-12 && fabs(y + 2.0) < 1e-12, "Clockwise ellipse");
    TEST_ASSERT(fractus_julia_sample_path(FRACTUS_JULIA_PATH_COUNT, &a, 0, 4, &x, &y)
                == FRACTUS_STATUS_INVALID_ARGUMENT, "Missing path");
    TEST_ASSERT(fractus_julia_sample_path(FRACTUS_JULIA_LINEAR, &a, 4, 4, &x, &y)
                == FRACTUS_STATUS_INVALID_ARGUMENT, "Frame outside cycle");
    return 1;
}

int main(void)
{
    printf("=== RUNNING FRACTAL TESTS ===\n");
    TEST_RUN(test_plane_point_and_zoom);
    TEST_RUN(test_extended_precision);
    TEST_RUN(test_hp_format);
    TEST_RUN(test_render_progress_stop);
    TEST_RUN(test_plasma_circular_progress);
    TEST_RUN(test_precision_paths_match);
    TEST_RUN(test_mandelbrot_rendering);
    TEST_RUN(test_julia_rendering);
    TEST_RUN(test_julia_paths);
    TEST_RUN(test_plasma_rendering);
    TEST_RUN(test_plasma_rectangular_gradient);
    TEST_RUN(test_plasma_fractint);
    TEST_RUN(test_palette_cycling);
    TEST_RUN(test_map_rendering);
    TEST_RUN(test_koch_rendering);
    TEST_RUN(test_sierpinski_triangle);
    TEST_RUN(test_sierpinski_carpet);
    TEST_RUN(test_dragon);
    TEST_RUN(test_peano);
    TEST_RUN(test_hilbert_2d);
    TEST_RUN(test_hilbert_3d);
    TEST_RUN(test_gosper);
    TEST_RUN(test_levy_c);
    TEST_RUN(test_deep_curve_zoom);
    TEST_RUN(test_lorenz_rendering);
    TEST_RUN(test_dadras_rendering);
    TEST_RUN(test_duffing_3d_rendering);
    TEST_REPORT();
}
