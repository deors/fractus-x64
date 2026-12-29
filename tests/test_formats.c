#include "test_common.h"
#include "io/formats.h"
#include "base/framebuffer.h"
#include <string.h>

static int test_config_defaults(void)
{
    fractus_config config;
    uint32_t i;

    TEST_ASSERT(fractus_config_init_default(&config) == FRACTUS_STATUS_OK, "Default config init failed");
    TEST_ASSERT_EQUAL_INT(250, config.iterations, "Default iterations mismatch");
    TEST_ASSERT_EQUAL_INT(4, config.escape_radius_squared, "Default escape radius mismatch");
    TEST_ASSERT_EQUAL_INT(250, config.biomorph_iterations, "Default biomorph iterations mismatch");
    TEST_ASSERT_EQUAL_INT(100, config.biomorph_escape_radius_squared, "Default biomorph radius mismatch");
    TEST_ASSERT_EQUAL_INT(10, config.biomorph_cutoff, "Default biomorph cutoff mismatch");
    TEST_ASSERT_EQUAL_INT(1337, (int)config.plasma_rectangular_seed, "Default rectangular plasma seed mismatch");
    TEST_ASSERT_EQUAL_INT(7331, (int)config.plasma_circular_seed, "Default circular plasma seed mismatch");
    TEST_ASSERT_EQUAL_INT(2718, (int)config.plasma_fractint_seed, "Default fractint plasma seed mismatch");
    TEST_ASSERT_EQUAL_INT(2, config.plasma_fractint_grain, "Default fractint plasma grain mismatch");
    TEST_ASSERT_EQUAL_INT(5, config.plasma_rectangular_dispersion, "Default rectangular dispersion mismatch");
    TEST_ASSERT_EQUAL_INT(320, config.plasma_circular_count, "Default circular count mismatch");
    TEST_ASSERT_EQUAL_INT(90, config.plasma_circular_radius, "Default circular radius mismatch");
    TEST_ASSERT_EQUAL_INT(FRACTUS_GRAPHIC_OUTPUT_DRSG, config.graphic_output_format, "Default graphic format mismatch");

    TEST_ASSERT_EQUAL_INT(121, config.default_palette[0].r, "Default palette entry 0 R mismatch");
    TEST_ASSERT_EQUAL_INT(61, config.default_palette[0].g, "Default palette entry 0 G mismatch");
    TEST_ASSERT_EQUAL_INT(121, config.default_palette[0].b, "Default palette entry 0 B mismatch");

    for (i = 0; i < FRACTUS_PALETTE_SPAN; ++i) {
        TEST_ASSERT_EQUAL_INT(config.palette[i].r, config.default_palette[i].r, "Palette R mismatch with default");
        TEST_ASSERT_EQUAL_INT(config.palette[i].g, config.default_palette[i].g, "Palette G mismatch with default");
        TEST_ASSERT_EQUAL_INT(config.palette[i].b, config.default_palette[i].b, "Palette B mismatch with default");
    }

    return 1;
}

static int test_config_save_and_load(void)
{
    fractus_config original;
    fractus_config loaded;
    const char *test_path = "test_fractus_temp.cfg";
    uint32_t i;

    TEST_ASSERT(fractus_config_init_default(&original) == FRACTUS_STATUS_OK, "Default config init failed");
    original.iterations = 500;
    original.escape_radius_squared = 250;
    original.biomorph_iterations = 25;
    original.biomorph_escape_radius_squared = 2000;
    original.biomorph_cutoff = 5;
    original.plasma_rectangular_seed = 4242u;
    original.plasma_circular_seed = 9999u;
    original.plasma_fractint_seed = 3141u;
    original.plasma_fractint_grain = 17;
    original.plasma_rectangular_dispersion = 42;
    original.plasma_circular_count = 640;
    original.plasma_circular_radius = 120;
    original.julia_animations[FRACTUS_JULIA_CIRCULAR] = (fractus_julia_animation){
        1, 0, 0, 37,
        {-12500, 525, 8750, -135, -700, 400, 9001, 7012, 1}
    };
    original.drawing_video_mode = 2;
    original.graphic_output_format = (uint8_t)FRACTUS_GRAPHIC_OUTPUT_PNG;

    for (i = 0; i < FRACTUS_PALETTE_SPAN; ++i) {
        original.palette[i].r = (uint8_t)(i & 0xFF);
        original.palette[i].g = (uint8_t)((i * 2u) & 0xFF);
        original.palette[i].b = (uint8_t)((i * 3u) & 0xFF);
        original.palette[i].a = 255u;
        original.default_palette[i].r = (uint8_t)((i * 4u) & 0xFF);
        original.default_palette[i].g = (uint8_t)((i * 5u) & 0xFF);
        original.default_palette[i].b = (uint8_t)((i * 6u) & 0xFF);
        original.default_palette[i].a = 255u;
    }

    TEST_ASSERT(fractus_config_save(test_path, &original) == FRACTUS_STATUS_OK, "Config save failed");
    TEST_ASSERT(fractus_config_load(test_path, &loaded) == FRACTUS_STATUS_OK, "Config load failed");

    TEST_ASSERT_EQUAL_INT(original.iterations, loaded.iterations, "Saved iterations mismatch");
    TEST_ASSERT_EQUAL_INT(original.escape_radius_squared, loaded.escape_radius_squared, "Saved radius mismatch");
    TEST_ASSERT_EQUAL_INT(original.biomorph_iterations, loaded.biomorph_iterations, "Saved biomorph iterations mismatch");
    TEST_ASSERT_EQUAL_INT(original.biomorph_escape_radius_squared, loaded.biomorph_escape_radius_squared, "Saved biomorph radius mismatch");
    TEST_ASSERT_EQUAL_INT(original.biomorph_cutoff, loaded.biomorph_cutoff, "Saved biomorph cutoff mismatch");
    TEST_ASSERT_EQUAL_INT((int)original.plasma_rectangular_seed, (int)loaded.plasma_rectangular_seed, "Saved rectangular seed mismatch");
    TEST_ASSERT_EQUAL_INT((int)original.plasma_circular_seed, (int)loaded.plasma_circular_seed, "Saved circular seed mismatch");
    TEST_ASSERT_EQUAL_INT((int)original.plasma_fractint_seed, (int)loaded.plasma_fractint_seed, "Saved fractint seed mismatch");
    TEST_ASSERT_EQUAL_INT(original.plasma_fractint_grain, loaded.plasma_fractint_grain, "Saved fractint grain mismatch");
    TEST_ASSERT_EQUAL_INT(42, loaded.plasma_rectangular_dispersion, "Saved rectangular dispersion mismatch");
    TEST_ASSERT_EQUAL_INT(640, loaded.plasma_circular_count, "Saved circular count mismatch");
    TEST_ASSERT_EQUAL_INT(120, loaded.plasma_circular_radius, "Saved circular radius mismatch");
    TEST_ASSERT_EQUAL_INT(37, loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].seconds, "Animation duration");
    TEST_ASSERT(loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].reverse && !loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].repeat &&
                !loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].ping_pong, "Animation playback flags");
    TEST_ASSERT(memcmp(loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].values, original.julia_animations[FRACTUS_JULIA_CIRCULAR].values,
                       sizeof(original.julia_animations[FRACTUS_JULIA_CIRCULAR].values)) == 0, "Animation coordinates");
    TEST_ASSERT_EQUAL_INT(original.drawing_video_mode, loaded.drawing_video_mode, "Saved video mode mismatch");
    TEST_ASSERT_EQUAL_INT(FRACTUS_GRAPHIC_OUTPUT_PNG, loaded.graphic_output_format, "Saved graphic format mismatch");

    for (i = 0; i < FRACTUS_PALETTE_SPAN; ++i) {
        TEST_ASSERT_EQUAL_INT(original.palette[i].r, loaded.palette[i].r, "Palette R mismatch");
        TEST_ASSERT_EQUAL_INT(original.palette[i].g, loaded.palette[i].g, "Palette G mismatch");
        TEST_ASSERT_EQUAL_INT(original.palette[i].b, loaded.palette[i].b, "Palette B mismatch");
        TEST_ASSERT_EQUAL_INT(original.default_palette[i].r, loaded.default_palette[i].r, "Default palette R mismatch");
        TEST_ASSERT_EQUAL_INT(original.default_palette[i].g, loaded.default_palette[i].g, "Default palette G mismatch");
        TEST_ASSERT_EQUAL_INT(original.default_palette[i].b, loaded.default_palette[i].b, "Default palette B mismatch");
    }

    remove(test_path);
    return 1;
}

static int test_palette_operations(void)
{
    fractus_palette pal;
    fractus_color_rgba8 color = {255, 128, 64, 255};
    fractus_color_rgba8 got = {0, 0, 0, 0};

    TEST_ASSERT(fractus_palette_init_default(&pal) == FRACTUS_STATUS_OK, "Palette default init failed");
    TEST_ASSERT(fractus_palette_set_entry(&pal, 42, color) == FRACTUS_STATUS_OK, "Set palette entry failed");
    TEST_ASSERT(fractus_palette_get_entry(&pal, 42, &got) == FRACTUS_STATUS_OK, "Get palette entry failed");

    TEST_ASSERT_EQUAL_INT(255, got.r, "Got R mismatch");
    TEST_ASSERT_EQUAL_INT(128, got.g, "Got G mismatch");
    TEST_ASSERT_EQUAL_INT(64, got.b, "Got B mismatch");

    return 1;
}

static int test_bmp_save_and_formats_roundtrip(void)
{
    fractus_indexed_image img;
    fractus_palette pal;
    fractus_size_u32 size = {80, 60};
    const char *bmp_path = "test_temp.bmp";
    FILE *f;
    uint8_t header[54];
    uint32_t i;

    TEST_ASSERT(fractus_indexed_image_init(&img, size) == FRACTUS_STATUS_OK, "Image init failed");
    TEST_ASSERT(fractus_palette_init_default(&pal) == FRACTUS_STATUS_OK, "Palette init failed");

    for (i = 0u; i < 80u * 60u; ++i) {
        img.pixels[i] = (uint8_t)(i % 256u);
    }

    TEST_ASSERT(fractus_bmp_save(bmp_path, &img, &pal) == FRACTUS_STATUS_OK, "BMP save failed");

    f = fopen(bmp_path, "rb");
    TEST_ASSERT(f != NULL, "Failed to open saved BMP");
    TEST_ASSERT(fread(header, sizeof(header), 1u, f) == 1u, "Failed to read BMP header");
    fclose(f);

    TEST_ASSERT(header[0] == 'B' && header[1] == 'M', "BMP magic mismatch");

    fractus_indexed_image_shutdown(&img);
    remove(bmp_path);
    return 1;
}

static int test_graphic_metadata_json_save(void)
{
    fractus_mandelbrot_params mandel = {
        .xmin = -2.1,
        .xmax = 0.8,
        .ymin = -1.2,
        .ymax = 1.2,
        .max_iterations = 250,
        .escape_radius_squared = 4.0,
        .inside_color_index = 0,
        .palette_offset = 16,
        .palette_span = 240,
        .color_mode = FRACTUS_MANDELBROT_COLOR_ESCAPE,
        .precise = FRACTUS_HP_WINDOW_ZERO
    };
    fractus_biomorph_params bio = {
        .xmin = -2.0,
        .xmax = 2.0,
        .ymin = -2.0,
        .ymax = 2.0,
        .constant_real = 0.5,
        .constant_imag = 0.0,
        .max_iterations = 250,
        .escape_radius_squared = 100.0,
        .cutoff = 10.0,
        .background_color_index = 0,
        .palette_offset = 16,
        .palette_span = 240,
        .equation = FRACTUS_BIOMORPH_EQ_Z3,
        .trap_mode = FRACTUS_BIOMORPH_TRAP_RE_OR_IM,
        .precise = FRACTUS_HP_WINDOW_ZERO
    };
    fractus_attractor_3d_params lorenz = {
        .sigma = 10.0,
        .rho = 28.0,
        .beta = 8.0 / 3.0,
        .dt = 0.01,
        .iterations = 10000,
        .projection = FRACTUS_FLOW_PROJECTION_XZ,
        .rot_x = 0.0,
        .rot_y = 0.0,
        .rot_z = 0.0,
        .palette_offset = 16,
        .palette_span = 240
    };
    const char *test_json = "test_metadata_temp.json";
    char buffer[2048];
    FILE *f;
    size_t bytes_read;

    fractus_graphic_metadata meta = fractus_graphic_metadata_from_mandelbrot(&mandel, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(test_json, &meta) == FRACTUS_STATUS_OK, "Mandelbrot JSON save failed");

    f = fopen(test_json, "r");
    TEST_ASSERT(f != NULL, "Failed to open saved Mandelbrot JSON");
    bytes_read = fread(buffer, 1, sizeof(buffer) - 1, f);
    buffer[bytes_read] = '\0';
    fclose(f);
    remove(test_json);

    TEST_ASSERT(strstr(buffer, "\"application\": \"Fractus-x64\"") != NULL, "JSON application missing");
    TEST_ASSERT(strstr(buffer, "\"fractal_type\": \"mandelbrot\"") != NULL, "JSON fractal_type missing");
    TEST_ASSERT(strstr(buffer, "\"max_iterations\": 250") != NULL, "JSON max_iterations missing");
    TEST_ASSERT(strstr(buffer, "\"color_mode\": \"escape\"") != NULL, "JSON color_mode missing");

    meta = fractus_graphic_metadata_from_biomorph(&bio, 800, 600);
    TEST_ASSERT(fractus_graphic_metadata_save_json(test_json, &meta) == FRACTUS_STATUS_OK, "Biomorph JSON save failed");
    f = fopen(test_json, "r");
    TEST_ASSERT(f != NULL, "Failed to open saved Biomorph JSON");
    bytes_read = fread(buffer, 1, sizeof(buffer) - 1, f);
    buffer[bytes_read] = '\0';
    fclose(f);
    remove(test_json);

    TEST_ASSERT(strstr(buffer, "\"fractal_type\": \"biomorph\"") != NULL, "JSON biomorph missing");
    TEST_ASSERT(strstr(buffer, "\"equation\": \"z^3+c\"") != NULL, "JSON equation missing");
    TEST_ASSERT(strstr(buffer, "\"trap_mode\": \"re_or_im\"") != NULL, "JSON trap_mode missing");

    meta = fractus_graphic_metadata_from_flow(&lorenz, 1024, 768);
    TEST_ASSERT(fractus_graphic_metadata_save_json(test_json, &meta) == FRACTUS_STATUS_OK, "Lorenz JSON save failed");
    f = fopen(test_json, "r");
    TEST_ASSERT(f != NULL, "Failed to open saved Lorenz JSON");
    bytes_read = fread(buffer, 1, sizeof(buffer) - 1, f);
    buffer[bytes_read] = '\0';
    fclose(f);
    remove(test_json);

    TEST_ASSERT(strstr(buffer, "\"fractal_type\": \"lorenz\"") != NULL, "JSON lorenz missing");
    TEST_ASSERT(strstr(buffer, "\"sigma\": 10") != NULL, "JSON sigma missing");
    TEST_ASSERT(strstr(buffer, "\"projection\": \"xz\"") != NULL, "JSON projection missing");

    return 1;
}

static int test_curve_metadata(void)
{
    const char *path = "test_koch.json";
    fractus_graphic_metadata loaded, saved = {.kind = FRACTUS_GRAPHIC_KIND_KOCH, .width = 640, .height = 480,
        .params.curve = {.level = FRACTUS_KOCH_MAX_LEVEL, .width = 3, .window = {1, -0.45, 0.6, -0.55, 0.25}}};
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK, "Save Koch");
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.width == 640 && loaded.height == 480 &&
        loaded.params.curve.level == FRACTUS_KOCH_MAX_LEVEL && loaded.params.curve.width == 3 &&
        loaded.params.curve.window.enabled && loaded.params.curve.window.xmin == -0.45 &&
        loaded.params.curve.window.ymax == 0.25, "Load Koch");
    saved.params.curve.level = FRACTUS_KOCH_MAX_LEVEL + 1;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_INVALID_ARGUMENT, "Invalid Koch level");
    saved.kind = FRACTUS_GRAPHIC_KIND_SIERPINSKI_TRIANGLE;
    saved.params.curve.level = FRACTUS_TRIANGLE_MAX_LEVEL;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.params.curve.level == FRACTUS_TRIANGLE_MAX_LEVEL && loaded.params.curve.width == 3 &&
        loaded.params.curve.window.xmin == -0.45 && loaded.params.curve.window.ymax == 0.25, "Load triangle");
    saved.params.curve.level = FRACTUS_TRIANGLE_MAX_LEVEL + 1;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_INVALID_ARGUMENT, "Invalid triangle level");
    saved.kind = FRACTUS_GRAPHIC_KIND_SIERPINSKI_CARPET;
    saved.params.curve.level = FRACTUS_CARPET_MAX_LEVEL;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.params.curve.level == FRACTUS_CARPET_MAX_LEVEL && loaded.params.curve.width == 3 &&
        loaded.params.curve.window.xmin == -0.45 && loaded.params.curve.window.ymax == 0.25, "Load carpet");
    saved.params.curve.level = FRACTUS_CARPET_MAX_LEVEL + 1;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_INVALID_ARGUMENT, "Invalid carpet level");
    saved.kind = FRACTUS_GRAPHIC_KIND_HEIGHWAY_DRAGON;
    saved.params.curve.level = FRACTUS_DRAGON_MAX_LEVEL;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.params.curve.level == FRACTUS_DRAGON_MAX_LEVEL &&
        loaded.params.curve.width == 3 && loaded.params.curve.window.xmin == -0.45, "Load dragon");
    saved.kind = FRACTUS_GRAPHIC_KIND_PEANO;
    saved.params.curve.level = FRACTUS_PEANO_MAX_LEVEL;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.params.curve.level == FRACTUS_PEANO_MAX_LEVEL &&
        loaded.params.curve.width == 3 && loaded.params.curve.window.xmin == -0.45, "Load Peano");

    saved.kind = FRACTUS_GRAPHIC_KIND_GOSPER;
    saved.params.curve.level = FRACTUS_GOSPER_MAX_LEVEL;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.params.curve.level == FRACTUS_GOSPER_MAX_LEVEL &&
        loaded.params.curve.width == 3 && loaded.params.curve.window.xmin == -0.45, "Load Gosper");

    saved.kind = FRACTUS_GRAPHIC_KIND_LEVY_C;
    saved.params.curve.level = FRACTUS_LEVY_MAX_LEVEL;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.params.curve.level == FRACTUS_LEVY_MAX_LEVEL &&
        loaded.params.curve.width == 3 && loaded.params.curve.window.xmin == -0.45, "Load Levy C");

    saved.kind = FRACTUS_GRAPHIC_KIND_HILBERT_2D;
    saved.params.curve.level = FRACTUS_HILBERT_2D_MAX_LEVEL;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.params.curve.level == FRACTUS_HILBERT_2D_MAX_LEVEL &&
        loaded.params.curve.width == 3 && loaded.params.curve.window.xmin == -0.45, "Load Hilbert 2D");
    saved.kind = FRACTUS_GRAPHIC_KIND_HILBERT_3D;
    saved.params.curve.level = FRACTUS_HILBERT_3D_MAX_LEVEL;
    saved.params.curve.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
    saved.params.curve.angles[0] = -35.3;
    saved.params.curve.angles[1] = 45;
    saved.params.curve.angles[2] = 10;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
        fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
        loaded.kind == saved.kind && loaded.params.curve.level == FRACTUS_HILBERT_3D_MAX_LEVEL &&
        loaded.params.curve.projection == FRACTUS_FLOW_PROJECTION_CUSTOM &&
        loaded.params.curve.angles[0] == -35.3 && loaded.params.curve.angles[1] == 45 &&
        loaded.params.curve.angles[2] == 10 && loaded.params.curve.window.xmin == -0.45, "Hilbert 3D camera");
    remove(path);
    return 1;
}

static int test_attractor_metadata(void)
{
    const char *path = "test_attractors.json";
    fractus_attractor_2d_params p = {1.3999999999999997, 0.3, -0.1, 0.02, 75, FRACTUS_MAP_MAX_STEPS, 8, 200, {1, -1.2, 0.4, -0.123, 0.3}, FRACTUS_MAP_HENON, 0, 0, 0, 0, 0, 0, 0};
    fractus_graphic_metadata saved = fractus_graphic_metadata_from_map(&p, 640, 480), loaded;
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK, "Save Henon");
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK, "Load Henon");
    fractus_attractor_2d_params q = loaded.params.map;
    TEST_ASSERT(loaded.kind == FRACTUS_GRAPHIC_KIND_HENON && loaded.width == 640 && loaded.height == 480 &&
                q.a == p.a && q.b == p.b && q.x0 == p.x0 && q.y0 == p.y0 && q.burn_in == p.burn_in &&
                q.iterations == p.iterations && q.palette_offset == p.palette_offset &&
                q.palette_span == p.palette_span && q.window.enabled &&
                q.window.xmin == p.window.xmin && q.window.xmax == p.window.xmax &&
                q.window.ymin == p.window.ymin && q.window.ymax == p.window.ymax, "Henon round trip");
    p.kind = FRACTUS_MAP_IKEDA;
    p.a = 0.9;
    p.b = 0.4;
    saved = fractus_graphic_metadata_from_map(&p, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_IKEDA && loaded.params.map.kind == FRACTUS_MAP_IKEDA &&
                loaded.params.map.a == p.a && loaded.params.map.b == p.b &&
                loaded.params.map.iterations == p.iterations && loaded.params.map.window.xmin == p.window.xmin,
                "Ikeda round trip");
    p = (fractus_attractor_2d_params){0.008, 0.05, 1, 1, 2000, 1000000, 1, 255, {0}, FRACTUS_MAP_GUMOWSKI_MIRA, -0.496, 0, 0, 0, 0, 0, 0};
    saved = fractus_graphic_metadata_from_map(&p, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_GUMOWSKI_MIRA && loaded.params.map.kind == p.kind &&
                loaded.params.map.mu == p.mu && loaded.params.map.a == p.a && loaded.params.map.b == p.b,
                "Gumowski-Mira round trip");
    p.kind = FRACTUS_MAP_PETER_DE_JONG;
    p.a = 1.4; p.b = -2.3; p.c = 2.4; p.d = -2.1;
    saved = fractus_graphic_metadata_from_map(&p, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_PETER_DE_JONG && loaded.params.map.kind == p.kind &&
                loaded.params.map.a == p.a && loaded.params.map.b == p.b &&
                loaded.params.map.c == p.c && loaded.params.map.d == p.d, "Peter de Jong round trip");
    p.kind = FRACTUS_MAP_PICKOVER;
    p.a = -1.7; p.b = 1.8; p.c = -1.9; p.d = -0.4;
    saved = fractus_graphic_metadata_from_map(&p, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_PICKOVER && loaded.params.map.kind == p.kind &&
                loaded.params.map.a == p.a && loaded.params.map.b == p.b &&
                loaded.params.map.c == p.c && loaded.params.map.d == p.d, "Pickover round trip");
    p.kind = FRACTUS_MAP_SVENSSON;
    p.a = 1.4; p.b = 1.56; p.c = 1.4; p.d = -1.6;
    saved = fractus_graphic_metadata_from_map(&p, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_SVENSSON && loaded.params.map.kind == p.kind &&
                loaded.params.map.a == p.a && loaded.params.map.b == p.b &&
                loaded.params.map.c == p.c && loaded.params.map.d == p.d, "Svensson round trip");
    fractus_attractor_2d_params icon = {.kind = FRACTUS_MAP_FIELD_GOLUBITSKY, .a = -2.5, .b = 5,
        .c = -1.9, .d = 1, .omega = 0.01, .symmetry = 5, .x0 = 0.01, .y0 = 0.01,
        .iterations = 1000000, .palette_offset = 1, .palette_span = 255};
    saved = fractus_graphic_metadata_from_map(&icon, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_FIELD_GOLUBITSKY && loaded.params.map.kind == icon.kind &&
                loaded.params.map.a == icon.a && loaded.params.map.b == icon.b &&
                loaded.params.map.c == icon.c && loaded.params.map.d == icon.d &&
                loaded.params.map.omega == icon.omega && loaded.params.map.symmetry == 5 &&
                loaded.params.map.iterations == 1000000, "Field-Golubitsky round trip");
    p.kind = FRACTUS_MAP_LOZI;
    p.a = 1.7; p.b = 0.5;
    saved = fractus_graphic_metadata_from_map(&p, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_LOZI && loaded.params.map.kind == p.kind &&
                loaded.params.map.a == p.a && loaded.params.map.b == p.b, "Lozi round trip");
    p = (fractus_attractor_2d_params){.kind = FRACTUS_MAP_DUFFING, .continuous = 1, .phase_deg = 122.75, .a = 0.2, .b = 0.3, .c = 1.1, .d = 1,
        .burn_in = 500, .iterations = 100000, .palette_offset = 1, .palette_span = 255};
    saved = fractus_graphic_metadata_from_map(&p, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_DUFFING && loaded.params.map.kind == p.kind &&
                loaded.params.map.a == p.a && loaded.params.map.b == p.b && loaded.params.map.c == p.c &&
                loaded.params.map.d == p.d && loaded.params.map.burn_in == 500 &&
                loaded.params.map.continuous && loaded.params.map.phase_deg == 122.75, "Duffing round trip");
    FILE *legacy = fopen(path, "w");
    TEST_ASSERT(legacy != NULL, "Open legacy Duffing metadata");
    fputs("{\"fractal_type\":\"duffing\",\"a\":0.2,\"b\":0.3,\"c\":1,\"d\":1,"
          "\"x0\":0,\"y0\":0,\"burn_in\":500,\"iterations\":100000,"
          "\"palette_offset\":1,\"palette_span\":255}", legacy);
    fclose(legacy);
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                !loaded.params.map.continuous && loaded.params.map.phase_deg == 0, "Legacy Duffing section");
    p = (fractus_attractor_2d_params){.kind = FRACTUS_MAP_TINKERBELL, .a = 0.9, .b = -0.6013, .c = 2, .d = 0.5,
        .x0 = -0.72, .y0 = -0.64, .iterations = 1000000, .burn_in = 1000, .palette_offset = 1, .palette_span = 255};
    saved = fractus_graphic_metadata_from_map(&p, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_TINKERBELL && loaded.params.map.kind == p.kind &&
                loaded.params.map.x0 == p.x0 && loaded.params.map.y0 == p.y0 &&
                loaded.params.map.a == p.a && loaded.params.map.b == p.b &&
                loaded.params.map.c == p.c && loaded.params.map.d == p.d, "Tinkerbell round trip");
    fractus_attractor_3d_params flow = {.sigma = 10, .rho = 28, .beta = 8.0 / 3.0, .dt = 0.01,
        .iterations = 10000, .window = {1, -12.125, 3.5, 15, 42}};
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK, "Save Lorenz window");
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.params.flow.window.enabled && loaded.params.flow.window.xmin == -12.125 &&
                loaded.params.flow.window.ymax == 42, "Load Lorenz window");
    flow.kind = FRACTUS_FLOW_SPROTT_F;
    flow.sigma = 0.49;
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK, "Save Sprott F");
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_SPROTT_F && loaded.params.flow.kind == FRACTUS_FLOW_SPROTT_F &&
                loaded.params.flow.sigma == 0.49 && loaded.params.flow.window.ymax == 42, "Load Sprott F");
    flow.kind = FRACTUS_FLOW_DADRAS;
    flow.sigma = 3;
    flow.rho = 2.7;
    flow.beta = 4.7;
    flow.d = 2;
    flow.e = 9;
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK, "Save Dadras");
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_DADRAS && loaded.params.flow.kind == FRACTUS_FLOW_DADRAS &&
                loaded.params.flow.sigma == 3 && loaded.params.flow.rho == 2.7 && loaded.params.flow.beta == 4.7 &&
                loaded.params.flow.d == 2 && loaded.params.flow.e == 9 && loaded.params.flow.window.ymax == 42,
                "Load Dadras");
    flow.d = flow.e = 0;
    flow.kind = FRACTUS_FLOW_CHEN;
    flow.sigma = 35;
    flow.rho = 3;
    flow.beta = 28;
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK, "Save Chen");
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_CHEN && loaded.params.flow.kind == FRACTUS_FLOW_CHEN &&
                loaded.params.flow.sigma == 35 && loaded.params.flow.rho == 3 &&
                loaded.params.flow.beta == 28 && loaded.params.flow.window.ymax == 42, "Load Chen");
    flow.kind = FRACTUS_FLOW_ROSSLER;
    flow.sigma = 0.2;
    flow.rho = 0.3;
    flow.beta = 5.7;
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK, "Save Rossler");
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_ROSSLER && loaded.params.flow.kind == FRACTUS_FLOW_ROSSLER &&
                loaded.params.flow.sigma == 0.2 && loaded.params.flow.rho == 0.3 &&
                loaded.params.flow.beta == 5.7 && loaded.params.flow.window.ymax == 42, "Load Rossler");
    flow.kind = FRACTUS_FLOW_AIZAWA;
    flow.d = 3.5;
    flow.e = 0.25;
    flow.f = 0.1;
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_AIZAWA && loaded.params.flow.kind == FRACTUS_FLOW_AIZAWA &&
                loaded.params.flow.d == 3.5 && loaded.params.flow.e == 0.25 && loaded.params.flow.f == 0.1 &&
                loaded.params.flow.sigma == 0.2 && loaded.params.flow.rho == 0.3 &&
                loaded.params.flow.beta == 5.7, "Aizawa round trip");
    flow.kind = FRACTUS_FLOW_THOMAS;
    flow.rho = 0.208186;
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_THOMAS && loaded.params.flow.kind == FRACTUS_FLOW_THOMAS &&
                loaded.params.flow.rho == 0.208186, "Thomas round trip");
    flow.kind = FRACTUS_FLOW_HALVORSEN;
    flow.sigma = 1.4;
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_HALVORSEN && loaded.params.flow.kind == FRACTUS_FLOW_HALVORSEN &&
                loaded.params.flow.sigma == 1.4 && loaded.params.flow.dt == flow.dt, "Halvorsen round trip");
    flow.kind = FRACTUS_FLOW_CHUA;
    flow.sigma = 15.6;
    flow.rho = 28;
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_CHUA && loaded.params.flow.kind == FRACTUS_FLOW_CHUA &&
                loaded.params.flow.sigma == 15.6 && loaded.params.flow.rho == 28, "Chua round trip");
    flow = (fractus_attractor_3d_params){.kind = FRACTUS_FLOW_DUFFING, .sigma = 0.2, .rho = 0.3,
        .beta = 1.1, .d = -0.5, .e = 91.25, .dt = 0.025, .iterations = 10000,
        .projection = FRACTUS_FLOW_PROJECTION_CUSTOM, .rot_x = 30, .rot_y = -20,
        .window = {1, -5, 5, -4, 4}, .palette_offset = 1, .palette_span = 255};
    saved = fractus_graphic_metadata_from_flow(&flow, 640, 480);
    TEST_ASSERT(fractus_graphic_metadata_save_json(path, &saved) == FRACTUS_STATUS_OK &&
                fractus_graphic_metadata_load_json(path, &loaded) == FRACTUS_STATUS_OK &&
                loaded.kind == FRACTUS_GRAPHIC_KIND_DUFFING_3D && loaded.params.flow.kind == FRACTUS_FLOW_DUFFING &&
                loaded.params.flow.sigma == flow.sigma && loaded.params.flow.rho == flow.rho &&
                loaded.params.flow.beta == flow.beta && loaded.params.flow.d == flow.d &&
                loaded.params.flow.e == flow.e && loaded.params.flow.rot_y == -20 &&
                loaded.params.flow.window.ymin == -4, "Duffing 3D round trip");
    FILE *file = fopen(path, "w");
    TEST_ASSERT(file != NULL, "Open incomplete JSON");
    fputs("{\"fractal_type\":\"henon\",\"width\":640,\"height\":480}", file);
    fclose(file);
    TEST_ASSERT(fractus_graphic_metadata_load_json(path, &loaded) != FRACTUS_STATUS_OK, "Incomplete Henon");
    remove(path);
    return 1;
}

static int test_graphic_metadata_json_load(void)
{
    fractus_biomorph_params bio = {
        .xmin = -2.5,
        .xmax = 2.5,
        .ymin = -1.8,
        .ymax = 1.8,
        .constant_real = 0.35,
        .constant_imag = -0.42,
        .max_iterations = 300,
        .escape_radius_squared = 50.0,
        .cutoff = 8.5,
        .background_color_index = 0,
        .palette_offset = 16,
        .palette_span = 240,
        .equation = FRACTUS_BIOMORPH_EQ_SIN_Z,
        .trap_mode = FRACTUS_BIOMORPH_TRAP_RE_AND_IM,
        .precise = FRACTUS_HP_WINDOW_ZERO
    };
    const char *test_json = "test_metadata_load_temp.json";
    fractus_graphic_metadata saved_meta = fractus_graphic_metadata_from_biomorph(&bio, 800, 600);
    fractus_graphic_metadata loaded_meta;

    TEST_ASSERT(fractus_graphic_metadata_save_json(test_json, &saved_meta) == FRACTUS_STATUS_OK, "JSON save failed");
    TEST_ASSERT(fractus_graphic_metadata_load_json(test_json, &loaded_meta) == FRACTUS_STATUS_OK, "JSON load failed");
    remove(test_json);

    TEST_ASSERT_EQUAL_INT(FRACTUS_GRAPHIC_KIND_BIOMORPH, loaded_meta.kind, "Loaded kind mismatch");
    TEST_ASSERT_EQUAL_INT(800, (int)loaded_meta.width, "Loaded width mismatch");
    TEST_ASSERT_EQUAL_INT(600, (int)loaded_meta.height, "Loaded height mismatch");
    TEST_ASSERT(fabs(loaded_meta.params.biomorph.xmin - (-2.5)) < 1e-6, "xmin mismatch");
    TEST_ASSERT(fabs(loaded_meta.params.biomorph.xmax - 2.5) < 1e-6, "xmax mismatch");
    TEST_ASSERT(fabs(loaded_meta.params.biomorph.constant_real - 0.35) < 1e-6, "constant_real mismatch");
    TEST_ASSERT(fabs(loaded_meta.params.biomorph.constant_imag - (-0.42)) < 1e-6, "constant_imag mismatch");
    TEST_ASSERT_EQUAL_INT(300, (int)loaded_meta.params.biomorph.max_iterations, "max_iterations mismatch");
    TEST_ASSERT(fabs(loaded_meta.params.biomorph.cutoff - 8.5) < 1e-6, "cutoff mismatch");
    TEST_ASSERT_EQUAL_INT(FRACTUS_BIOMORPH_EQ_SIN_Z, loaded_meta.params.biomorph.equation, "equation mismatch");
    TEST_ASSERT_EQUAL_INT(FRACTUS_BIOMORPH_TRAP_RE_AND_IM, loaded_meta.params.biomorph.trap_mode, "trap_mode mismatch");

    {
        fractus_plasma_params plasma = {2718u, 2, FRACTUS_PALETTE_OFFSET, FRACTUS_PALETTE_SPAN};

        saved_meta = fractus_graphic_metadata_from_plasma_fractint(&plasma, 640u, 480u);
        TEST_ASSERT(fractus_graphic_metadata_save_json(test_json, &saved_meta) == FRACTUS_STATUS_OK, "Plasma fractint JSON save failed");
        TEST_ASSERT(fractus_graphic_metadata_load_json(test_json, &loaded_meta) == FRACTUS_STATUS_OK, "Plasma fractint JSON load failed");
        remove(test_json);
        TEST_ASSERT_EQUAL_INT(FRACTUS_GRAPHIC_KIND_PLASMA_FRACTINT, loaded_meta.kind, "Plasma fractint kind mismatch");
        TEST_ASSERT_EQUAL_INT(640, (int)loaded_meta.width, "Plasma fractint width mismatch");
        TEST_ASSERT_EQUAL_INT(480, (int)loaded_meta.height, "Plasma fractint height mismatch");
        TEST_ASSERT_EQUAL_INT(2718, (int)loaded_meta.params.plasma_fractint.seed, "Plasma fractint seed mismatch");
        TEST_ASSERT_EQUAL_INT(2, (int)loaded_meta.params.plasma_fractint.dispersion, "Plasma fractint grain mismatch");
        TEST_ASSERT_EQUAL_INT(FRACTUS_PALETTE_OFFSET, loaded_meta.params.plasma_fractint.palette_offset, "Plasma fractint offset mismatch");
        TEST_ASSERT_EQUAL_INT(FRACTUS_PALETTE_SPAN, loaded_meta.params.plasma_fractint.palette_span, "Plasma fractint span mismatch");
    }

    return 1;
}

static int graphic_roundtrip(uint32_t width, uint32_t height, int expected_mode)
{
    fractus_indexed_image image;
    fractus_indexed_image loaded;
    fractus_palette palette;
    fractus_palette loaded_palette;
    fractus_size_u32 size;
    uint16_t video_mode;
    const char *path = "test_graphic_mode_temp.drsg";
    uint8_t loaded_pixel;

    size.width = width;
    size.height = height;
    video_mode = 0xffffu;
    memset(&loaded, 0, sizeof(loaded));
    TEST_ASSERT(fractus_indexed_image_init(&image, size) == FRACTUS_STATUS_OK, "Image init failed");
    TEST_ASSERT(fractus_palette_init_default(&palette) == FRACTUS_STATUS_OK, "Palette init failed");
    image.pixels[0] = 17u;
    image.pixels[(size_t)(height - 1u) * image.pitch_pixels + (width - 1u)] = 219u;
    image.pixels[((size_t)height / 2u) * image.pitch_pixels + (width / 2u)] = 64u;

    TEST_ASSERT(fractus_drsg_save(path, &image, &palette) == FRACTUS_STATUS_OK, "Graphic save failed");
    TEST_ASSERT(fractus_drsg_load(path, &loaded, &loaded_palette, &video_mode) == FRACTUS_STATUS_OK, "Graphic load failed");
    TEST_ASSERT_EQUAL_INT(expected_mode, (int)video_mode, "Graphic video mode mismatch");
    TEST_ASSERT_EQUAL_INT((int)width, (int)loaded.size.width, "Loaded width mismatch");
    TEST_ASSERT_EQUAL_INT((int)height, (int)loaded.size.height, "Loaded height mismatch");
    TEST_ASSERT_EQUAL_INT(17, loaded.pixels[0], "Origin pixel mismatch");
    loaded_pixel = loaded.pixels[(size_t)(height - 1u) * loaded.pitch_pixels + (width - 1u)];
    TEST_ASSERT_EQUAL_INT(219, loaded_pixel, "Corner pixel mismatch");
    loaded_pixel = loaded.pixels[((size_t)height / 2u) * loaded.pitch_pixels + (width / 2u)];
    TEST_ASSERT_EQUAL_INT(64, loaded_pixel, "Center pixel mismatch");

    fractus_indexed_image_shutdown(&loaded);
    fractus_indexed_image_shutdown(&image);
    remove(path);
    return 1;
}

static int test_graphic_video_mode_roundtrip(void)
{
    fractus_indexed_image image;
    fractus_palette palette;
    fractus_size_u32 unknown_size = {100u, 50u};
    const char *path = "test_graphic_mode_temp.drsg";

    if (!graphic_roundtrip(640u, 480u, 2) ||
        !graphic_roundtrip(3840u, 2160u, 11) ||
        !graphic_roundtrip(1440u, 900u, 12) ||
        !graphic_roundtrip(1920u, 1200u, 13) ||
        !graphic_roundtrip(2880u, 1800u, 14)) {
        return 0;
    }

    TEST_ASSERT(fractus_indexed_image_init(&image, unknown_size) == FRACTUS_STATUS_OK, "Unknown image init failed");
    TEST_ASSERT(fractus_palette_init_default(&palette) == FRACTUS_STATUS_OK, "Unknown palette init failed");
    TEST_ASSERT(
        fractus_drsg_save(path, &image, &palette) == FRACTUS_STATUS_UNSUPPORTED,
        "Unknown size should stay unsupported");
    fractus_indexed_image_shutdown(&image);
    remove(path);
    return 1;
}

static int write_cfg_u8(FILE *file, uint8_t value)
{
    return fputc((int)value, file) != EOF;
}

static int write_cfg_u16(FILE *file, uint16_t value)
{
    return write_cfg_u8(file, (uint8_t)(value & 0xffu)) &&
        write_cfg_u8(file, (uint8_t)((value >> 8) & 0xffu));
}

static int write_cfg_u32(FILE *file, uint32_t value)
{
    return write_cfg_u16(file, (uint16_t)(value & 0xffffu)) &&
        write_cfg_u16(file, (uint16_t)((value >> 16) & 0xffffu));
}

static int write_cfg_header(FILE *file, uint16_t version, uint16_t header_size)
{
    return write_cfg_u8(file, FRACTUS_CONFIG_MAGIC_0) &&
        write_cfg_u8(file, FRACTUS_CONFIG_MAGIC_1) &&
        write_cfg_u8(file, FRACTUS_CONFIG_MAGIC_2) &&
        write_cfg_u8(file, FRACTUS_CONFIG_MAGIC_3) &&
        write_cfg_u16(file, version) &&
        write_cfg_u16(file, header_size);
}

static int write_cfg_u8_record(FILE *file, uint16_t id, uint8_t value)
{
    return write_cfg_u16(file, id) && write_cfg_u32(file, 1u) && write_cfg_u8(file, value);
}

static int write_cfg_i16_record(FILE *file, uint16_t id, int16_t value)
{
    return write_cfg_u16(file, id) && write_cfg_u32(file, 2u) && write_cfg_u16(file, (uint16_t)value);
}

static int write_cfg_u32_record(FILE *file, uint16_t id, uint32_t value)
{
    return write_cfg_u16(file, id) && write_cfg_u32(file, 4u) && write_cfg_u32(file, value);
}

static void preset_rejected_config(fractus_config *config)
{
    memset(config, 0, sizeof(*config));
    config->iterations = 111;
    config->graphic_output_format = (uint8_t)FRACTUS_GRAPHIC_OUTPUT_PNG;
    config->plasma_rectangular_seed = 7u;
}

static int rejected_config_unchanged(const fractus_config *config)
{
    return config->iterations == 111 &&
        config->graphic_output_format == (uint8_t)FRACTUS_GRAPHIC_OUTPUT_PNG &&
        config->plasma_rectangular_seed == 7u;
}

static int test_config_records(void)
{
    fractus_config original;
    fractus_config loaded;
    const char *path = "test_fractus_records.cfg";
    FILE *file;

    remove(path);
    TEST_ASSERT(fractus_config_init_default(&original) == FRACTUS_STATUS_OK, "Record init failed");
    original.plasma_fractint_grain = 0;
    original.plasma_rectangular_dispersion = 900;
    original.plasma_circular_count = 2;
    original.plasma_circular_radius = 0;
    original.julia_animations[FRACTUS_JULIA_CIRCULAR].seconds = 0;
    original.julia_animations[FRACTUS_JULIA_CIRCULAR].values[FRACTUS_CIRCLE_RADIUS] = -1;
    original.plasma_rectangular_seed = 0u;
    TEST_ASSERT(fractus_config_save(path, &original) == FRACTUS_STATUS_OK, "Normalize grain 0 save failed");
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_OK, "Normalize grain 0 load failed");
    TEST_ASSERT_EQUAL_INT(2, loaded.plasma_fractint_grain, "Grain 0 should save as 2");
    TEST_ASSERT_EQUAL_INT(5, loaded.plasma_rectangular_dispersion, "Dispersion 900 should save as 5");
    TEST_ASSERT_EQUAL_INT(320, loaded.plasma_circular_count, "Count 2 should save as 320");
    TEST_ASSERT_EQUAL_INT(90, loaded.plasma_circular_radius, "Radius 0 should save as 90");
    TEST_ASSERT_EQUAL_INT(15, loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].seconds, "Default cycle");
    TEST_ASSERT_EQUAL_INT(7885, loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].values[FRACTUS_CIRCLE_RADIUS], "Default radius");
    TEST_ASSERT_EQUAL_INT(1337, (int)loaded.plasma_rectangular_seed, "Rectangular seed 0 should save as 1337");

    original.plasma_fractint_grain = 99;
    TEST_ASSERT(fractus_config_save(path, &original) == FRACTUS_STATUS_OK, "Normalize grain 99 save failed");
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_OK, "Normalize grain 99 load failed");
    TEST_ASSERT_EQUAL_INT(2, loaded.plasma_fractint_grain, "Grain 99 should save as 2");
    TEST_ASSERT_EQUAL_INT(1337, (int)loaded.plasma_rectangular_seed, "Rectangular seed should stay normalized");

    preset_rejected_config(&loaded);
    file = fopen(path, "wb");
    TEST_ASSERT(file != NULL, "Foreign file create failed");
    TEST_ASSERT(fwrite("\x01\x01\x01\x01\x01\x01\x01", 1u, 7u, file) == 7u, "Foreign file write failed");
    fclose(file);
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_ERROR, "Foreign file should be rejected");
    TEST_ASSERT(rejected_config_unchanged(&loaded), "Foreign file mutated the caller");

    preset_rejected_config(&loaded);
    file = fopen(path, "wb");
    TEST_ASSERT(file != NULL, "Truncated record create failed");
    TEST_ASSERT(write_cfg_header(file, FRACTUS_CONFIG_VERSION, FRACTUS_CONFIG_HEADER_SIZE), "Truncated header write failed");
    TEST_ASSERT(write_cfg_u16(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_GRAIN), "Truncated id write failed");
    TEST_ASSERT(write_cfg_u32(file, 2u), "Truncated size write failed");
    fclose(file);
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_ERROR, "Truncated record should be rejected");
    TEST_ASSERT(rejected_config_unchanged(&loaded), "Truncated record mutated the caller");

    preset_rejected_config(&loaded);
    file = fopen(path, "wb");
    TEST_ASSERT(file != NULL, "Version file create failed");
    TEST_ASSERT(write_cfg_header(file, 2u, FRACTUS_CONFIG_HEADER_SIZE), "Version header write failed");
    TEST_ASSERT(write_cfg_i16_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_ITERATIONS, 432), "Version record write failed");
    fclose(file);
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_ERROR, "Version 2 should be rejected");
    TEST_ASSERT(rejected_config_unchanged(&loaded), "Version 2 mutated the caller");

    preset_rejected_config(&loaded);
    file = fopen(path, "wb");
    TEST_ASSERT(file != NULL, "Short header create failed");
    TEST_ASSERT(write_cfg_header(file, FRACTUS_CONFIG_VERSION, 6u), "Short header write failed");
    fclose(file);
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_ERROR, "Header size 6 should be rejected");
    TEST_ASSERT(rejected_config_unchanged(&loaded), "Short header mutated the caller");

    file = fopen(path, "wb");
    TEST_ASSERT(file != NULL, "Padded header create failed");
    TEST_ASSERT(write_cfg_header(file, FRACTUS_CONFIG_VERSION, 10u), "Padded header write failed");
    TEST_ASSERT(write_cfg_u16(file, 0u), "Padded header bytes write failed");
    TEST_ASSERT(write_cfg_i16_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_ITERATIONS, 432), "Padded iterations write failed");
    fclose(file);
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_OK, "Padded header load failed");
    TEST_ASSERT_EQUAL_INT(432, loaded.iterations, "Padded header iterations mismatch");
    TEST_ASSERT_EQUAL_INT(2, loaded.plasma_fractint_grain, "Padded header should keep the default grain");

    file = fopen(path, "wb");
    TEST_ASSERT(file != NULL, "Header-only create failed");
    TEST_ASSERT(write_cfg_header(file, FRACTUS_CONFIG_VERSION, FRACTUS_CONFIG_HEADER_SIZE), "Header-only write failed");
    fclose(file);
    loaded.iterations = 9;
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_OK, "Header-only load failed");
    TEST_ASSERT_EQUAL_INT(250, loaded.iterations, "Header-only iterations mismatch");
    TEST_ASSERT_EQUAL_INT(5, loaded.plasma_rectangular_dispersion, "Header-only dispersion mismatch");
    TEST_ASSERT_EQUAL_INT(320, loaded.plasma_circular_count, "Header-only circle count mismatch");
    TEST_ASSERT_EQUAL_INT(90, loaded.plasma_circular_radius, "Header-only radius mismatch");
    TEST_ASSERT_EQUAL_INT(15, loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].seconds, "Default cycle");
    TEST_ASSERT_EQUAL_INT(7885, loaded.julia_animations[FRACTUS_JULIA_CIRCULAR].values[FRACTUS_CIRCLE_RADIUS], "Default radius");
    TEST_ASSERT_EQUAL_INT(121, loaded.palette[0].r, "Header-only palette R mismatch");
    TEST_ASSERT_EQUAL_INT(61, loaded.palette[0].g, "Header-only palette G mismatch");
    TEST_ASSERT_EQUAL_INT(121, loaded.palette[0].b, "Header-only palette B mismatch");

    file = fopen(path, "wb");
    TEST_ASSERT(file != NULL, "Custom record create failed");
    TEST_ASSERT(write_cfg_header(file, FRACTUS_CONFIG_VERSION, FRACTUS_CONFIG_HEADER_SIZE), "Custom header write failed");
    TEST_ASSERT(write_cfg_u8_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_DRAWING_VIDEO_MODE, 2u), "Custom video write failed");
    TEST_ASSERT(write_cfg_u8_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_GRAPHIC_OUTPUT_FORMAT, 9u), "Custom format write failed");
    TEST_ASSERT(write_cfg_i16_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_ITERATIONS, 111), "Custom iterations write failed");
    TEST_ASSERT(write_cfg_i16_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_ITERATIONS, 777), "Custom iterations rewrite failed");
    TEST_ASSERT(write_cfg_i16_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_GRAIN, 17), "Custom grain write failed");
    TEST_ASSERT(write_cfg_u16(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_GRAIN) && write_cfg_u32(file, 1u) && write_cfg_u8(file, 9u), "Wrong-size grain write failed");
    TEST_ASSERT(write_cfg_u16(file, 200u) && write_cfg_u32(file, 3u) && write_cfg_u8(file, 0xAAu) && write_cfg_u8(file, 0xBBu) && write_cfg_u8(file, 0xCCu), "Unknown record write failed");
    TEST_ASSERT(write_cfg_u32_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_FRACTINT_SEED, 31415u), "Custom fractint seed write failed");
    TEST_ASSERT(write_cfg_u32_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_RECTANGULAR_SEED, 0u), "Custom rectangular seed write failed");
    TEST_ASSERT(write_cfg_u32_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_SEED, 0u), "Custom circular seed write failed");
    TEST_ASSERT(write_cfg_i16_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_RECTANGULAR_DISPERSION, 900), "Custom dispersion write failed");
    TEST_ASSERT(write_cfg_i16_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_COUNT, 2), "Custom count write failed");
    TEST_ASSERT(write_cfg_i16_record(file, (uint16_t)FRACTUS_CONFIG_RECORD_PLASMA_CIRCULAR_RADIUS, 0), "Custom radius write failed");
    fclose(file);
    TEST_ASSERT(fractus_config_load(path, &loaded) == FRACTUS_STATUS_OK, "Custom record load failed");
    TEST_ASSERT_EQUAL_INT(2, loaded.drawing_video_mode, "Custom video mode mismatch");
    TEST_ASSERT_EQUAL_INT(FRACTUS_GRAPHIC_OUTPUT_DRSG, loaded.graphic_output_format, "Format 9 should fall back to drsg");
    TEST_ASSERT_EQUAL_INT(777, loaded.iterations, "Last iterations record should win");
    TEST_ASSERT_EQUAL_INT(17, loaded.plasma_fractint_grain, "Wrong-size grain should be skipped");
    TEST_ASSERT_EQUAL_INT(31415, (int)loaded.plasma_fractint_seed, "Unknown record should not desync the fractint seed");
    TEST_ASSERT_EQUAL_INT(1337, (int)loaded.plasma_rectangular_seed, "Zero rectangular seed should fall back");
    TEST_ASSERT_EQUAL_INT(7331, (int)loaded.plasma_circular_seed, "Zero circular seed should fall back");
    TEST_ASSERT_EQUAL_INT(5, loaded.plasma_rectangular_dispersion, "Dispersion 900 should fall back to 5");
    TEST_ASSERT_EQUAL_INT(320, loaded.plasma_circular_count, "Count 2 should fall back to 320");
    TEST_ASSERT_EQUAL_INT(90, loaded.plasma_circular_radius, "Radius 0 should fall back to 90");
    TEST_ASSERT_EQUAL_INT(121, loaded.palette[0].r, "Missing palette R should stay default");
    TEST_ASSERT_EQUAL_INT(61, loaded.palette[0].g, "Missing palette G should stay default");
    TEST_ASSERT_EQUAL_INT(121, loaded.palette[0].b, "Missing palette B should stay default");

    remove(path);
    return 1;
}

static int indexed_roundtrip(const char *path, uint8_t format, uint32_t width, uint32_t height, int expected_mode)
{
    fractus_indexed_image image;
    fractus_indexed_image loaded;
    fractus_palette palette;
    fractus_palette loaded_palette;
    fractus_size_u32 size;
    fractus_color_rgba8 color = {12u, 34u, 56u, 255u};
    uint16_t video_mode = 0xffffu;

    size.width = width;
    size.height = height;
    memset(&loaded, 0, sizeof(loaded));
    TEST_ASSERT(fractus_indexed_image_init(&image, size) == FRACTUS_STATUS_OK, "Indexed init failed");
    TEST_ASSERT(fractus_palette_init_default(&palette) == FRACTUS_STATUS_OK, "Indexed palette init failed");
    TEST_ASSERT(fractus_palette_set_entry(&palette, 16u, color) == FRACTUS_STATUS_OK, "Indexed palette set failed");
    image.pixels[0] = 16u;
    image.pixels[(size_t)(height - 1u) * image.pitch_pixels + (width - 1u)] = 200u;

    TEST_ASSERT(fractus_indexed_graphic_save(path, &image, &palette, format) == FRACTUS_STATUS_OK, "Indexed save failed");
    TEST_ASSERT(fractus_indexed_graphic_load(path, &loaded, &loaded_palette, &video_mode) == FRACTUS_STATUS_OK, "Indexed load failed");
    TEST_ASSERT_EQUAL_INT((int)width, (int)loaded.size.width, "Indexed width mismatch");
    TEST_ASSERT_EQUAL_INT((int)height, (int)loaded.size.height, "Indexed height mismatch");
    TEST_ASSERT_EQUAL_INT(16, loaded.pixels[0], "Indexed origin mismatch");
    TEST_ASSERT_EQUAL_INT(200, loaded.pixels[(size_t)(height - 1u) * loaded.pitch_pixels + (width - 1u)], "Indexed corner mismatch");
    TEST_ASSERT_EQUAL_INT(12, loaded_palette.entries[16].r, "Indexed palette R mismatch");
    TEST_ASSERT_EQUAL_INT(34, loaded_palette.entries[16].g, "Indexed palette G mismatch");
    TEST_ASSERT_EQUAL_INT(56, loaded_palette.entries[16].b, "Indexed palette B mismatch");
    TEST_ASSERT_EQUAL_INT(expected_mode, (int)video_mode, "Indexed video mode mismatch");

    fractus_indexed_image_shutdown(&loaded);
    fractus_indexed_image_shutdown(&image);
    remove(path);
    return 1;
}

static int test_indexed_graphic_roundtrip(void)
{
    if (!indexed_roundtrip("test_indexed_temp.drsg", (uint8_t)FRACTUS_GRAPHIC_OUTPUT_DRSG, 640u, 480u, 2) ||
        !indexed_roundtrip("test_indexed_temp.png", (uint8_t)FRACTUS_GRAPHIC_OUTPUT_PNG, 80u, 60u, 0) ||
        !indexed_roundtrip("test_indexed_temp.png", (uint8_t)FRACTUS_GRAPHIC_OUTPUT_PNG, 100u, 50u, 0) ||
        !indexed_roundtrip("test_indexed_temp.bmp", (uint8_t)FRACTUS_GRAPHIC_OUTPUT_BMP, 80u, 60u, 0) ||
        !indexed_roundtrip("test_indexed_temp.bmp", (uint8_t)FRACTUS_GRAPHIC_OUTPUT_BMP, 81u, 3u, 0)) {
        return 0;
    }

    return 1;
}

int main(void)
{
    printf("=== RUNNING FORMATS & CONFIG TESTS ===\n");
    TEST_RUN(test_config_defaults);
    TEST_RUN(test_config_save_and_load);
    TEST_RUN(test_config_records);
    TEST_RUN(test_indexed_graphic_roundtrip);
    TEST_RUN(test_palette_operations);
    TEST_RUN(test_bmp_save_and_formats_roundtrip);
    TEST_RUN(test_graphic_metadata_json_save);
    TEST_RUN(test_attractor_metadata);
    TEST_RUN(test_curve_metadata);
    TEST_RUN(test_graphic_metadata_json_load);
    TEST_RUN(test_graphic_video_mode_roundtrip);
    TEST_REPORT();
}
