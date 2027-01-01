#include "io/formats.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

fractus_graphic_metadata fractus_graphic_metadata_from_mandelbrot(
    const fractus_mandelbrot_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = FRACTUS_GRAPHIC_KIND_MANDELBROT;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.mandelbrot = *params;
    }
    return meta;
}

fractus_graphic_metadata fractus_graphic_metadata_from_mandelbrot_dem(
    const fractus_mandelbrot_dem_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = FRACTUS_GRAPHIC_KIND_MANDELBROT_DEM;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.mandelbrot_dem = *params;
    }
    return meta;
}

fractus_graphic_metadata fractus_graphic_metadata_from_julia(
    const fractus_julia_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = FRACTUS_GRAPHIC_KIND_JULIA;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.julia = *params;
    }
    return meta;
}

fractus_graphic_metadata fractus_graphic_metadata_from_julia_dem(
    const fractus_julia_dem_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = FRACTUS_GRAPHIC_KIND_JULIA_DEM;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.julia_dem = *params;
    }
    return meta;
}

fractus_graphic_metadata fractus_graphic_metadata_from_biomorph(
    const fractus_biomorph_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = FRACTUS_GRAPHIC_KIND_BIOMORPH;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.biomorph = *params;
    }
    return meta;
}

fractus_graphic_metadata fractus_graphic_metadata_from_plasma_rectangular(
    const fractus_plasma_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = FRACTUS_GRAPHIC_KIND_PLASMA_RECTANGULAR;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.plasma_rectangular = *params;
    }
    return meta;
}

fractus_graphic_metadata fractus_graphic_metadata_from_plasma_fractint(
    const fractus_plasma_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = FRACTUS_GRAPHIC_KIND_PLASMA_FRACTINT;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.plasma_fractint = *params;
    }
    return meta;
}

fractus_graphic_metadata fractus_graphic_metadata_from_plasma_circular(
    const fractus_plasma_circular_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = FRACTUS_GRAPHIC_KIND_PLASMA_CIRCULAR;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.plasma_circular = *params;
    }
    return meta;
}

static fractus_graphic_kind map_graphic_kind(fractus_map_kind kind)
{
    switch (kind) {
    case FRACTUS_MAP_TINKERBELL: return FRACTUS_GRAPHIC_KIND_TINKERBELL;
    case FRACTUS_MAP_LOZI: return FRACTUS_GRAPHIC_KIND_LOZI;
    case FRACTUS_MAP_DUFFING: return FRACTUS_GRAPHIC_KIND_DUFFING;
    case FRACTUS_MAP_FIELD_GOLUBITSKY: return FRACTUS_GRAPHIC_KIND_FIELD_GOLUBITSKY;
    case FRACTUS_MAP_SVENSSON: return FRACTUS_GRAPHIC_KIND_SVENSSON;
    case FRACTUS_MAP_PICKOVER: return FRACTUS_GRAPHIC_KIND_PICKOVER;
    case FRACTUS_MAP_PETER_DE_JONG: return FRACTUS_GRAPHIC_KIND_PETER_DE_JONG;
    case FRACTUS_MAP_GUMOWSKI_MIRA: return FRACTUS_GRAPHIC_KIND_GUMOWSKI_MIRA;
    case FRACTUS_MAP_IKEDA: return FRACTUS_GRAPHIC_KIND_IKEDA;
    default: return FRACTUS_GRAPHIC_KIND_HENON;
    }
}

fractus_graphic_metadata fractus_graphic_metadata_from_map(
    const fractus_attractor_2d_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = map_graphic_kind(params ? params->kind : FRACTUS_MAP_HENON);
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.map = *params;
    }
    return meta;
}

fractus_graphic_metadata fractus_graphic_metadata_from_flow(
    const fractus_attractor_3d_params *params,
    uint32_t width,
    uint32_t height)
{
    fractus_graphic_metadata meta;
    memset(&meta, 0, sizeof(meta));
    meta.kind = params && params->kind == FRACTUS_FLOW_DUFFING ? FRACTUS_GRAPHIC_KIND_DUFFING_3D :
        params && params->kind == FRACTUS_FLOW_CHUA ? FRACTUS_GRAPHIC_KIND_CHUA :
        params && params->kind == FRACTUS_FLOW_SPROTT_F ? FRACTUS_GRAPHIC_KIND_SPROTT_F :
        params && params->kind == FRACTUS_FLOW_HALVORSEN ? FRACTUS_GRAPHIC_KIND_HALVORSEN :
        params && params->kind == FRACTUS_FLOW_THOMAS ? FRACTUS_GRAPHIC_KIND_THOMAS :
        params && params->kind == FRACTUS_FLOW_AIZAWA ? FRACTUS_GRAPHIC_KIND_AIZAWA :
        params && params->kind == FRACTUS_FLOW_DADRAS ? FRACTUS_GRAPHIC_KIND_DADRAS :
        params && params->kind == FRACTUS_FLOW_CHEN ? FRACTUS_GRAPHIC_KIND_CHEN :
        params && params->kind == FRACTUS_FLOW_ROSSLER ? FRACTUS_GRAPHIC_KIND_ROSSLER : FRACTUS_GRAPHIC_KIND_LORENZ;
    meta.width = width;
    meta.height = height;
    if (params != NULL) {
        meta.params.flow = *params;
    }
    return meta;
}

static const char *const projection_names[] = {"xz", "xy", "yz", "custom"};

static void save_attractor_window(FILE *file, const fractus_attractor_window *window)
{
    if (!window->enabled) return;
    fprintf(file, "    \"xmin\": %.17g,\n", window->xmin);
    fprintf(file, "    \"xmax\": %.17g,\n", window->xmax);
    fprintf(file, "    \"ymin\": %.17g,\n", window->ymin);
    fprintf(file, "    \"ymax\": %.17g,\n", window->ymax);
}

static void write_animation(FILE *file, const fractus_video_metadata *video)
{
    const fractus_julia_animation *a = &video->settings;
    const int16_t *v = a->values;
    const double scale = FRACTUS_ANIMATION_SCALE;
    const char *paths[] = {"linear", "circular", "elliptical"};

    fprintf(file, "  \"animation\": {\n");
    fprintf(file, "    \"path\": \"%s\",\n", paths[video->path]);
    if (video->path == FRACTUS_JULIA_LINEAR) {
        fprintf(file, "    \"start_real\": %.4f, \"start_imag\": %.4f,\n",
            v[FRACTUS_START_REAL] / scale, v[FRACTUS_START_IMAG] / scale);
        fprintf(file, "    \"end_real\": %.4f, \"end_imag\": %.4f,\n",
            v[FRACTUS_END_REAL] / scale, v[FRACTUS_END_IMAG] / scale);
    } else {
        fprintf(file, "    \"center_real\": %.4f, \"center_imag\": %.4f,\n",
            v[FRACTUS_CENTER_REAL] / scale, v[FRACTUS_CENTER_IMAG] / scale);
        if (video->path == FRACTUS_JULIA_CIRCULAR) {
            fprintf(file, "    \"radius\": %.4f,\n", v[FRACTUS_CIRCLE_RADIUS] / scale);
        } else {
            fprintf(file, "    \"radius_x\": %.4f, \"radius_y\": %.4f,\n",
                v[FRACTUS_RADIUS_X] / scale, v[FRACTUS_RADIUS_Y] / scale);
        }
    }
    fprintf(file, "    \"reverse\": %s,\n", a->reverse ? "true" : "false");
    fprintf(file, "    \"repeat\": %s,\n", a->repeat ? "true" : "false");
    fprintf(file, "    \"ping_pong\": %s,\n", video->path == FRACTUS_JULIA_LINEAR && a->ping_pong ? "true" : "false");
    fprintf(file, "    \"cycle_seconds\": %d,\n", a->seconds);
    fprintf(file, "    \"fps\": %u,\n", (unsigned)video->fps);
    fprintf(file, "    \"frame_count\": %u,\n", (unsigned)video->frames);
    fprintf(file, "    \"duration_seconds\": %.9f\n", (double)video->frames / video->fps);
    fprintf(file, "  },\n");
}

static fractus_status save_json(const char *path, const fractus_graphic_metadata *metadata,
    const fractus_video_metadata *video)
{
    FILE *file;

    if (path == NULL || metadata == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    fprintf(file, "{\n");
    fprintf(file, "  \"application\": \"Fractus-x64\",\n");
    fprintf(file, "  \"version\": 1,\n");
    if (video) write_animation(file, video);

    switch (metadata->kind) {
    case FRACTUS_GRAPHIC_KIND_MANDELBROT:
        fprintf(file, "  \"fractal_type\": \"mandelbrot\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"coordinates\": {\n");
        fprintf(file, "    \"xmin\": %.16g,\n", metadata->params.mandelbrot.xmin);
        fprintf(file, "    \"xmax\": %.16g,\n", metadata->params.mandelbrot.xmax);
        fprintf(file, "    \"ymin\": %.16g,\n", metadata->params.mandelbrot.ymin);
        fprintf(file, "    \"ymax\": %.16g\n", metadata->params.mandelbrot.ymax);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        fprintf(file, "    \"max_iterations\": %u,\n", (unsigned)metadata->params.mandelbrot.max_iterations);
        fprintf(file, "    \"escape_radius_squared\": %.16g,\n", metadata->params.mandelbrot.escape_radius_squared);
        fprintf(file, "    \"inside_color_index\": %u,\n", (unsigned)metadata->params.mandelbrot.inside_color_index);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.mandelbrot.palette_offset);
        fprintf(file, "    \"palette_span\": %u,\n", (unsigned)metadata->params.mandelbrot.palette_span);
        fprintf(file, "    \"color_mode\": \"%s\"\n",
            (metadata->params.mandelbrot.color_mode == FRACTUS_MANDELBROT_COLOR_SMOOTH) ? "smooth" : "escape");
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_MANDELBROT_DEM:
        fprintf(file, "  \"fractal_type\": \"mandelbrot_dem\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"coordinates\": {\n");
        fprintf(file, "    \"xmin\": %.16g,\n", metadata->params.mandelbrot_dem.xmin);
        fprintf(file, "    \"xmax\": %.16g,\n", metadata->params.mandelbrot_dem.xmax);
        fprintf(file, "    \"ymin\": %.16g,\n", metadata->params.mandelbrot_dem.ymin);
        fprintf(file, "    \"ymax\": %.16g\n", metadata->params.mandelbrot_dem.ymax);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        fprintf(file, "    \"max_iterations\": %u,\n", (unsigned)metadata->params.mandelbrot_dem.max_iterations);
        fprintf(file, "    \"escape_radius_squared\": %.16g,\n", metadata->params.mandelbrot_dem.escape_radius_squared);
        fprintf(file, "    \"inside_color_index\": %u,\n", (unsigned)metadata->params.mandelbrot_dem.inside_color_index);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.mandelbrot_dem.palette_offset);
        fprintf(file, "    \"palette_span\": %u,\n", (unsigned)metadata->params.mandelbrot_dem.palette_span);
        fprintf(file, "    \"color_mode\": \"%s\"\n",
            (metadata->params.mandelbrot_dem.color_mode == FRACTUS_MANDELBROT_DEM_COLOR_GRADIENT) ? "gradient" : "boundary");
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_JULIA:
        fprintf(file, "  \"fractal_type\": \"julia\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"coordinates\": {\n");
        fprintf(file, "    \"xmin\": %.16g,\n", metadata->params.julia.xmin);
        fprintf(file, "    \"xmax\": %.16g,\n", metadata->params.julia.xmax);
        fprintf(file, "    \"ymin\": %.16g,\n", metadata->params.julia.ymin);
        fprintf(file, "    \"ymax\": %.16g\n", metadata->params.julia.ymax);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        fprintf(file, "    \"constant_real\": %.16g,\n", metadata->params.julia.constant_real);
        fprintf(file, "    \"constant_imag\": %.16g,\n", metadata->params.julia.constant_imag);
        fprintf(file, "    \"max_iterations\": %u,\n", (unsigned)metadata->params.julia.max_iterations);
        fprintf(file, "    \"escape_radius_squared\": %.16g,\n", metadata->params.julia.escape_radius_squared);
        fprintf(file, "    \"inside_color_index\": %u,\n", (unsigned)metadata->params.julia.inside_color_index);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.julia.palette_offset);
        fprintf(file, "    \"palette_span\": %u,\n", (unsigned)metadata->params.julia.palette_span);
        fprintf(file, "    \"color_mode\": \"%s\"\n",
            (metadata->params.julia.color_mode == FRACTUS_JULIA_COLOR_SMOOTH) ? "smooth" : "escape");
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_JULIA_DEM:
        fprintf(file, "  \"fractal_type\": \"julia_dem\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"coordinates\": {\n");
        fprintf(file, "    \"xmin\": %.16g,\n", metadata->params.julia_dem.xmin);
        fprintf(file, "    \"xmax\": %.16g,\n", metadata->params.julia_dem.xmax);
        fprintf(file, "    \"ymin\": %.16g,\n", metadata->params.julia_dem.ymin);
        fprintf(file, "    \"ymax\": %.16g\n", metadata->params.julia_dem.ymax);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        fprintf(file, "    \"constant_real\": %.16g,\n", metadata->params.julia_dem.constant_real);
        fprintf(file, "    \"constant_imag\": %.16g,\n", metadata->params.julia_dem.constant_imag);
        fprintf(file, "    \"max_iterations\": %u,\n", (unsigned)metadata->params.julia_dem.max_iterations);
        fprintf(file, "    \"escape_radius_squared\": %.16g,\n", metadata->params.julia_dem.escape_radius_squared);
        fprintf(file, "    \"inside_color_index\": %u,\n", (unsigned)metadata->params.julia_dem.inside_color_index);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.julia_dem.palette_offset);
        fprintf(file, "    \"palette_span\": %u,\n", (unsigned)metadata->params.julia_dem.palette_span);
        fprintf(file, "    \"color_mode\": \"%s\"\n",
            (metadata->params.julia_dem.color_mode == FRACTUS_JULIA_DEM_COLOR_GRADIENT) ? "gradient" : "boundary");
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_BIOMORPH:
        fprintf(file, "  \"fractal_type\": \"biomorph\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"coordinates\": {\n");
        fprintf(file, "    \"xmin\": %.16g,\n", metadata->params.biomorph.xmin);
        fprintf(file, "    \"xmax\": %.16g,\n", metadata->params.biomorph.xmax);
        fprintf(file, "    \"ymin\": %.16g,\n", metadata->params.biomorph.ymin);
        fprintf(file, "    \"ymax\": %.16g\n", metadata->params.biomorph.ymax);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        fprintf(file, "    \"constant_real\": %.16g,\n", metadata->params.biomorph.constant_real);
        fprintf(file, "    \"constant_imag\": %.16g,\n", metadata->params.biomorph.constant_imag);
        fprintf(file, "    \"max_iterations\": %u,\n", (unsigned)metadata->params.biomorph.max_iterations);
        fprintf(file, "    \"escape_radius_squared\": %.16g,\n", metadata->params.biomorph.escape_radius_squared);
        fprintf(file, "    \"cutoff\": %.16g,\n", metadata->params.biomorph.cutoff);
        fprintf(file, "    \"background_color_index\": %u,\n", (unsigned)metadata->params.biomorph.background_color_index);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.biomorph.palette_offset);
        fprintf(file, "    \"palette_span\": %u,\n", (unsigned)metadata->params.biomorph.palette_span);
        {
            const char *eq_str = "z^2+c";
            const char *trap_str = "re_or_im";
            switch (metadata->params.biomorph.equation) {
            case FRACTUS_BIOMORPH_EQ_Z2: eq_str = "z^2+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z3: eq_str = "z^3+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z4: eq_str = "z^4+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z5: eq_str = "z^5+c"; break;
            case FRACTUS_BIOMORPH_EQ_SIN_Z: eq_str = "sin(z)+c"; break;
            case FRACTUS_BIOMORPH_EQ_EXP_Z: eq_str = "exp(z)+c"; break;
            }
            switch (metadata->params.biomorph.trap_mode) {
            case FRACTUS_BIOMORPH_TRAP_RE_OR_IM: trap_str = "re_or_im"; break;
            case FRACTUS_BIOMORPH_TRAP_RE_AND_IM: trap_str = "re_and_im"; break;
            case FRACTUS_BIOMORPH_TRAP_SOLO_RE: trap_str = "solo_re"; break;
            case FRACTUS_BIOMORPH_TRAP_SOLO_IM: trap_str = "solo_im"; break;
            }
            fprintf(file, "    \"equation\": \"%s\",\n", eq_str);
            fprintf(file, "    \"trap_mode\": \"%s\"\n", trap_str);
        }
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_RECTANGULAR:
        fprintf(file, "  \"fractal_type\": \"plasma_rectangular\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        fprintf(file, "    \"seed\": %u,\n", (unsigned)metadata->params.plasma_rectangular.seed);
        fprintf(file, "    \"dispersion\": %d,\n", (int)metadata->params.plasma_rectangular.dispersion);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.plasma_rectangular.palette_offset);
        fprintf(file, "    \"palette_span\": %u\n", (unsigned)metadata->params.plasma_rectangular.palette_span);
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_FRACTINT:
        fprintf(file, "  \"fractal_type\": \"plasma_fractint\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        fprintf(file, "    \"seed\": %u,\n", (unsigned)metadata->params.plasma_fractint.seed);
        fprintf(file, "    \"grain\": %d,\n", (int)metadata->params.plasma_fractint.dispersion);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.plasma_fractint.palette_offset);
        fprintf(file, "    \"palette_span\": %u\n", (unsigned)metadata->params.plasma_fractint.palette_span);
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_CIRCULAR:
        fprintf(file, "  \"fractal_type\": \"plasma_circular\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        fprintf(file, "    \"seed\": %u,\n", (unsigned)metadata->params.plasma_circular.seed);
        fprintf(file, "    \"circle_count\": %d,\n", (int)metadata->params.plasma_circular.circle_count);
        fprintf(file, "    \"max_radius\": %d,\n", (int)metadata->params.plasma_circular.max_radius);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.plasma_circular.palette_offset);
        fprintf(file, "    \"palette_span\": %u\n", (unsigned)metadata->params.plasma_circular.palette_span);
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_NEWTON: {
        const fractus_newton_params *p = &metadata->params.newton;
        fprintf(file, "  \"fractal_type\": \"newton\",\n");
        fprintf(file, "  \"resolution\": {\"width\": %u, \"height\": %u},\n",metadata->width,metadata->height);
        fprintf(file, "  \"parameters\": {\n    \"%s\": \"%s\",\n",
            p->model >= NEWTON_SINE ? "function" : "polynomial",
            (unsigned)p->model < NEWTON_MODELS ? fractus_newton_equations[p->model] : "");
        fprintf(file, "    \"a_real\": %.17g, \"a_imag\": %.17g,\n",p->a_real,p->a_imag);
        fprintf(file, "    \"c_real\": %.17g, \"c_imag\": %.17g,\n",p->c_real,p->c_imag);
        if (p->mode == NEWTON_ESCAPE) fprintf(file, "    \"escape_radius\": %.17g,\n",p->escape_radius);
        save_attractor_window(file,&p->window);
        fprintf(file, "    \"degree\": %d, \"iterations\": %d, \"tolerance_exponent\": %d, \"color_mode\": %d\n  }\n",
            p->degree,p->iterations,p->precision,p->mode);
        break;
    }
    case FRACTUS_GRAPHIC_KIND_FERN: {
        const fractus_fern_params *p = &metadata->params.fern;
        fprintf(file, "  \"fractal_type\": \"fern\",\n");
        if ((unsigned)p->model < FERN_COUNT) {
            fprintf(file, "  \"model_name\": \"%s\", \"credit\": \"%s\",\n",
                fractus_fern_names[p->model],fractus_fern_credit(p->model));
            fprintf(file, "  \"source\": \"%s\",\n",fractus_fern_sources[p->model]);
        }
        fprintf(file, "  \"resolution\": {\"width\": %u, \"height\": %u},\n",metadata->width,metadata->height);
        fprintf(file, "  \"parameters\": {\n");
        save_attractor_window(file,&p->window);
        fprintf(file, "    \"model\": %d, \"exponent\": %d, \"seed\": %d,\n",p->model,p->exponent,p->seed);
        fprintf(file, "    \"initial_angle\": %d,\n",p->angle);
        fprintf(file, "    \"bend\": %d, \"width_percent\": %d, \"color_mode\": %d\n  }\n",
            p->bend,p->width_percent,p->palette);
        break;
    }
    case FRACTUS_GRAPHIC_KIND_HONDA: {
        const fractus_honda_params *p = &metadata->params.honda;
        fprintf(file, "  \"fractal_type\": \"honda\",\n");
        fprintf(file, "  \"resolution\": {\"width\": %u, \"height\": %u},\n", metadata->width, metadata->height);
        fprintf(file, "  \"parameters\": {\n");
        save_attractor_window(file, &p->window);
        fprintf(file, "    \"model\": %d, \"level\": %d, \"trunk_width\": %d,\n", p->model,p->level,p->width);
        fprintf(file, "    \"variation\": %d, \"seed\": %d, \"natural_palette\": %d,\n",
            p->variation,p->seed,p->palette != HONDA_FRACTUS);
        fprintf(file, "    \"branching\": %d, \"termination\": %d, \"similarity_dimension\": %.12g,\n",
            p->branching,p->termination,fractus_honda_dimension(p));
        fprintf(file, "    \"leaves\": %d, \"growth\": %.17g,\n",p->leaves != HONDA_BARE,p->growth);
        fprintf(file, "    \"color_mode\": %d, \"leaf_shape\": %d,\n",p->palette,p->leaves);
        if (p->palette == HONDA_SEASONS)
            fprintf(file, "    \"season_phase\": %.17g,\n",p->season_phase);
        fprintf(file, "    \"ratio1\": %.17g, \"ratio2\": %.17g, \"divergence\": %.17g,\n",
            p->ratio[0],p->ratio[1],p->divergence);
        fprintf(file, "    \"projection\": \"%s\",\n",
            (unsigned)p->projection <= FRACTUS_FLOW_PROJECTION_CUSTOM ? projection_names[p->projection] : "");
        fprintf(file, "    \"angle1\": %.17g, \"angle2\": %.17g,\n",p->angle[0],p->angle[1]);
        fprintf(file, "    \"rot_x\": %.17g, \"rot_y\": %.17g, \"rot_z\": %.17g\n  }\n",
            p->rotation[0],p->rotation[1],p->rotation[2]);
        break;
    }
    case FRACTUS_GRAPHIC_KIND_MOUNTAINS: {
        const fractus_mountain_params *p = &metadata->params.mountains;
        fprintf(file, "  \"fractal_type\": \"mountains\",\n");
        fprintf(file, "  \"resolution\": {\"width\": %u, \"height\": %u},\n", metadata->width, metadata->height);
        fprintf(file, "  \"parameters\": {\n");
        save_attractor_window(file, &p->window);
        fprintf(file, "    \"seed\": %d, \"level\": %d, \"roughness\": %.17g,\n", p->seed, p->level, p->roughness);
        fprintf(file, "    \"height_scale\": %.17g, \"sea\": %d, \"snow\": %d,\n", p->height, p->sea, p->snow);
        fprintf(file, "    \"terrain_mode\": %d, \"natural_palette\": %d,\n", p->mode, p->natural);
        fprintf(file, "    \"projection\": \"%s\",\n",
            (unsigned)p->projection <= FRACTUS_FLOW_PROJECTION_CUSTOM ? projection_names[p->projection] : "");
        fprintf(file, "    \"rot_x\": %.17g, \"rot_y\": %.17g, \"rot_z\": %.17g\n  }\n",
            p->angles[0], p->angles[1], p->angles[2]);
        break;
    }
    case FRACTUS_GRAPHIC_KIND_HILBERT_3D:
    case FRACTUS_GRAPHIC_KIND_LEVY_C:
    case FRACTUS_GRAPHIC_KIND_GOSPER:
    case FRACTUS_GRAPHIC_KIND_HILBERT_2D:
    case FRACTUS_GRAPHIC_KIND_PEANO:
    case FRACTUS_GRAPHIC_KIND_HEIGHWAY_DRAGON:
    case FRACTUS_GRAPHIC_KIND_SIERPINSKI_CARPET:
    case FRACTUS_GRAPHIC_KIND_SIERPINSKI_TRIANGLE:
    case FRACTUS_GRAPHIC_KIND_KOCH:
        fprintf(file, "  \"fractal_type\": \"%s\",\n", metadata->kind == FRACTUS_GRAPHIC_KIND_KOCH ?
            "koch_snowflake" : metadata->kind == FRACTUS_GRAPHIC_KIND_HILBERT_3D ?
            "hilbert_3d" : metadata->kind == FRACTUS_GRAPHIC_KIND_LEVY_C ?
            "levy_c" : metadata->kind == FRACTUS_GRAPHIC_KIND_GOSPER ?
            "gosper" : metadata->kind == FRACTUS_GRAPHIC_KIND_HILBERT_2D ?
            "hilbert_2d" : metadata->kind == FRACTUS_GRAPHIC_KIND_PEANO ?
            "peano" : metadata->kind == FRACTUS_GRAPHIC_KIND_HEIGHWAY_DRAGON ?
            "heighway_dragon" : metadata->kind == FRACTUS_GRAPHIC_KIND_SIERPINSKI_CARPET ?
            "sierpinski_carpet" : "sierpinski_triangle");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        save_attractor_window(file, &metadata->params.curve.window);
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_HILBERT_3D) {
            const fractus_curve_params *p = &metadata->params.curve;
            fprintf(file, "    \"projection\": \"%s\",\n",
                (unsigned)p->projection <= FRACTUS_FLOW_PROJECTION_CUSTOM ? projection_names[p->projection] : "");
            fprintf(file, "    \"rot_x\": %.17g,\n    \"rot_y\": %.17g,\n    \"rot_z\": %.17g,\n",
                p->angles[0], p->angles[1], p->angles[2]);
        }
        fprintf(file, "    \"level\": %d,\n", (int)metadata->params.curve.level);
        fprintf(file, "    \"line_width\": %d\n", (int)metadata->params.curve.width);
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_TINKERBELL:
    case FRACTUS_GRAPHIC_KIND_LOZI:
    case FRACTUS_GRAPHIC_KIND_DUFFING:
    case FRACTUS_GRAPHIC_KIND_FIELD_GOLUBITSKY:
    case FRACTUS_GRAPHIC_KIND_SVENSSON:
    case FRACTUS_GRAPHIC_KIND_PICKOVER:
    case FRACTUS_GRAPHIC_KIND_PETER_DE_JONG:
    case FRACTUS_GRAPHIC_KIND_GUMOWSKI_MIRA:
    case FRACTUS_GRAPHIC_KIND_IKEDA:
    case FRACTUS_GRAPHIC_KIND_HENON:
        fprintf(file, "  \"fractal_type\": \"%s\",\n", metadata->kind == FRACTUS_GRAPHIC_KIND_TINKERBELL ? "tinkerbell" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_LOZI ? "lozi" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_DUFFING ? "duffing" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_FIELD_GOLUBITSKY ? "field_golubitsky" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_SVENSSON ? "svensson" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_PICKOVER ? "pickover" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_PETER_DE_JONG ? "peter_de_jong" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_GUMOWSKI_MIRA ? "gumowski_mira" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_IKEDA ? "ikeda" : "henon");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        save_attractor_window(file, &metadata->params.map.window);
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_DUFFING) {
            fprintf(file, "    \"representation\": \"%s\",\n", metadata->params.map.continuous ? "continuous" : "poincare");
            fprintf(file, "    \"phase_deg\": %.17g,\n", metadata->params.map.phase_deg);
        }
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_FIELD_GOLUBITSKY) {
            fprintf(file, "    \"omega\": %.17g,\n", metadata->params.map.omega);
            fprintf(file, "    \"symmetry\": %d,\n", (int)metadata->params.map.symmetry);
        }
        if (fractus_map_has_at_least_four_coefficients(metadata->params.map.kind)) {
            fprintf(file, "    \"c\": %.17g,\n", metadata->params.map.c);
            fprintf(file, "    \"d\": %.17g,\n", metadata->params.map.d);
        }
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_GUMOWSKI_MIRA)
            fprintf(file, "    \"mu\": %.17g,\n", metadata->params.map.mu);
        fprintf(file, "    \"%s\": %.17g,\n", metadata->kind == FRACTUS_GRAPHIC_KIND_IKEDA ? "u" : "a", metadata->params.map.a);
        fprintf(file, "    \"%s\": %.17g,\n", metadata->kind == FRACTUS_GRAPHIC_KIND_IKEDA ? "phase" : "b", metadata->params.map.b);
        fprintf(file, "    \"x0\": %.17g,\n", metadata->params.map.x0);
        fprintf(file, "    \"y0\": %.17g,\n", metadata->params.map.y0);
        fprintf(file, "    \"burn_in\": %u,\n", (unsigned)metadata->params.map.burn_in);
        fprintf(file, "    \"iterations\": %llu,\n", (unsigned long long)metadata->params.map.iterations);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.map.palette_offset);
        fprintf(file, "    \"palette_span\": %u\n", (unsigned)metadata->params.map.palette_span);
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_DUFFING_3D:
    case FRACTUS_GRAPHIC_KIND_CHUA:
    case FRACTUS_GRAPHIC_KIND_SPROTT_F:
    case FRACTUS_GRAPHIC_KIND_HALVORSEN:
    case FRACTUS_GRAPHIC_KIND_THOMAS:
    case FRACTUS_GRAPHIC_KIND_AIZAWA:
    case FRACTUS_GRAPHIC_KIND_DADRAS:
    case FRACTUS_GRAPHIC_KIND_CHEN:
    case FRACTUS_GRAPHIC_KIND_ROSSLER:
    case FRACTUS_GRAPHIC_KIND_LORENZ:
        fprintf(file, "  \"fractal_type\": \"%s\",\n",
            metadata->kind == FRACTUS_GRAPHIC_KIND_DUFFING_3D ? "duffing_3d" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_CHUA ? "chua" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_SPROTT_F ? "sprott_f" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_HALVORSEN ? "halvorsen" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_THOMAS ? "thomas" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_AIZAWA ? "aizawa" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_DADRAS ? "dadras" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_CHEN ? "chen" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_ROSSLER ? "rossler" : "lorenz");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  },\n");
        fprintf(file, "  \"parameters\": {\n");
        save_attractor_window(file, &metadata->params.flow.window);
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_AIZAWA || metadata->kind == FRACTUS_GRAPHIC_KIND_DADRAS) {
            fprintf(file, "    \"d\": %.17g,\n", metadata->params.flow.d);
            fprintf(file, "    \"e\": %.17g,\n", metadata->params.flow.e);
            if (metadata->kind == FRACTUS_GRAPHIC_KIND_AIZAWA)
                fprintf(file, "    \"f\": %.17g,\n", metadata->params.flow.f);
        }
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_DUFFING_3D) {
            fprintf(file, "    \"a\": %.17g,\n", metadata->params.flow.sigma);
            fprintf(file, "    \"b\": %.17g,\n", metadata->params.flow.rho);
            fprintf(file, "    \"c\": %.17g,\n", metadata->params.flow.beta);
            fprintf(file, "    \"d\": %.17g,\n", metadata->params.flow.d);
            fprintf(file, "    \"phase_deg\": %.17g,\n", metadata->params.flow.e);
        } else if (metadata->kind == FRACTUS_GRAPHIC_KIND_CHUA) {
            fprintf(file, "    \"alpha\": %.17g,\n", metadata->params.flow.sigma);
            fprintf(file, "    \"beta\": %.17g,\n", metadata->params.flow.rho);
        } else {
            if (metadata->kind != FRACTUS_GRAPHIC_KIND_THOMAS)
                fprintf(file, "    \"%s\": %.16g,\n", metadata->kind != FRACTUS_GRAPHIC_KIND_LORENZ ? "a" : "sigma", metadata->params.flow.sigma);
            if (metadata->kind != FRACTUS_GRAPHIC_KIND_HALVORSEN && metadata->kind != FRACTUS_GRAPHIC_KIND_SPROTT_F)
                fprintf(file, "    \"%s\": %.16g,\n", metadata->kind != FRACTUS_GRAPHIC_KIND_LORENZ ? "b" : "rho", metadata->params.flow.rho);
            if (metadata->kind != FRACTUS_GRAPHIC_KIND_THOMAS && metadata->kind != FRACTUS_GRAPHIC_KIND_HALVORSEN && metadata->kind != FRACTUS_GRAPHIC_KIND_SPROTT_F)
                fprintf(file, "    \"%s\": %.16g,\n", metadata->kind != FRACTUS_GRAPHIC_KIND_LORENZ ? "c" : "beta", metadata->params.flow.beta);
        }
        fprintf(file, "    \"dt\": %.16g,\n", metadata->params.flow.dt);
        fprintf(file, "    \"iterations\": %u,\n", (unsigned)metadata->params.flow.iterations);
        {
            const char *proj_str = "xz";
            switch (metadata->params.flow.projection) {
            case FRACTUS_FLOW_PROJECTION_XZ: proj_str = "xz"; break;
            case FRACTUS_FLOW_PROJECTION_XY: proj_str = "xy"; break;
            case FRACTUS_FLOW_PROJECTION_YZ: proj_str = "yz"; break;
            case FRACTUS_FLOW_PROJECTION_CUSTOM: proj_str = "custom"; break;
            }
            fprintf(file, "    \"projection\": \"%s\",\n", proj_str);
        }
        fprintf(file, "    \"rot_x\": %.16g,\n", metadata->params.flow.rot_x);
        fprintf(file, "    \"rot_y\": %.16g,\n", metadata->params.flow.rot_y);
        fprintf(file, "    \"rot_z\": %.16g,\n", metadata->params.flow.rot_z);
        fprintf(file, "    \"palette_offset\": %u,\n", (unsigned)metadata->params.flow.palette_offset);
        fprintf(file, "    \"palette_span\": %u\n", (unsigned)metadata->params.flow.palette_span);
        fprintf(file, "  }\n");
        break;

    case FRACTUS_GRAPHIC_KIND_UNKNOWN:
    default:
        fprintf(file, "  \"fractal_type\": \"unknown\",\n");
        fprintf(file, "  \"resolution\": {\n");
        fprintf(file, "    \"width\": %u,\n", (unsigned)metadata->width);
        fprintf(file, "    \"height\": %u\n", (unsigned)metadata->height);
        fprintf(file, "  }\n");
        break;
    }

    fprintf(file, "}\n");
    int failed = ferror(file);
    return fclose(file) != 0 || failed ? FRACTUS_STATUS_ERROR : FRACTUS_STATUS_OK;
}

fractus_status fractus_graphic_metadata_save_json(
    const char *path,
    const fractus_graphic_metadata *metadata)
{
    return save_json(path, metadata, NULL);
}

fractus_status fractus_video_metadata_save_json(const char *path, const fractus_video_metadata *video)
{
    if (!video || !video->fps || (unsigned)video->path >= FRACTUS_JULIA_PATH_COUNT) {
        return FRACTUS_STATUS_ERROR;
    }
    return save_json(path, &video->drawing, video);
}

static int fractus_json_parse_string(const char *json, const char *key, char *out, size_t out_size)
{
    char search_key[128];
    const char *pos;
    const char *start;
    const char *end;
    size_t len;

    if (json == NULL || key == NULL || out == NULL || out_size == 0u) {
        return 0;
    }

    (void)snprintf(search_key, sizeof(search_key), "\"%s\"", key);
    pos = strstr(json, search_key);
    if (pos == NULL) {
        return 0;
    }
    pos += strlen(search_key);
    while (*pos == ' ' || *pos == '\t' || *pos == '\r' || *pos == '\n' || *pos == ':') {
        ++pos;
    }
    if (*pos != '"') {
        return 0;
    }
    start = pos + 1;
    end = strchr(start, '"');
    if (end == NULL) {
        return 0;
    }
    len = (size_t)(end - start);
    if (len + 1u > out_size) {
        len = out_size - 1u;
    }
    memcpy(out, start, len);
    out[len] = '\0';
    return 1;
}

static int fractus_json_parse_double(const char *json, const char *key, double *out)
{
    char search_key[128];
    const char *pos;
    char *endptr;

    if (json == NULL || key == NULL || out == NULL) {
        return 0;
    }

    (void)snprintf(search_key, sizeof(search_key), "\"%s\"", key);
    pos = strstr(json, search_key);
    if (pos == NULL) {
        return 0;
    }
    pos += strlen(search_key);
    while (*pos == ' ' || *pos == '\t' || *pos == '\r' || *pos == '\n' || *pos == ':') {
        ++pos;
    }
    *out = strtod(pos, &endptr);
    return (endptr != pos);
}

static int fractus_json_parse_uint32(const char *json, const char *key, uint32_t *out)
{
    double val;
    if (fractus_json_parse_double(json, key, &val)) {
        *out = (uint32_t)val;
        return 1;
    }
    return 0;
}

static int fractus_json_parse_int32(const char *json, const char *key, int32_t *out)
{
    double val;
    if (fractus_json_parse_double(json, key, &val)) {
        *out = (int32_t)val;
        return 1;
    }
    return 0;
}

static int fractus_json_parse_uint8(const char *json, const char *key, uint8_t *out)
{
    double val;
    if (fractus_json_parse_double(json, key, &val)) {
        *out = (uint8_t)val;
        return 1;
    }
    return 0;
}

static int fractus_json_parse_uint16(const char *json, const char *key, uint16_t *out)
{
    double val;
    if (fractus_json_parse_double(json, key, &val)) {
        if (val < 0.0) {
            val = 0.0;
        }
        if (val > 65535.0) {
            val = 65535.0;
        }
        *out = (uint16_t)val;
        return 1;
    }
    return 0;
}

static int load_attractor_window(const char *buffer, fractus_attractor_window *window)
{
    window->enabled = strstr(buffer, "\"xmin\"") || strstr(buffer, "\"xmax\"") ||
        strstr(buffer, "\"ymin\"") || strstr(buffer, "\"ymax\"");
    return !window->enabled ||
        (fractus_json_parse_double(buffer, "xmin", &window->xmin) &&
         fractus_json_parse_double(buffer, "xmax", &window->xmax) &&
         fractus_json_parse_double(buffer, "ymin", &window->ymin) &&
         fractus_json_parse_double(buffer, "ymax", &window->ymax) &&
         fractus_attractor_window_valid(window));
}

static int read_projection(const char *buffer, fractus_flow_projection *out)
{
    char name[16];
    if (!fractus_json_parse_string(buffer, "projection", name, sizeof name)) return 0;
    for (int i = 0; i <= FRACTUS_FLOW_PROJECTION_CUSTOM; ++i) {
        if (!strcmp(name, projection_names[i])) {
            *out = (fractus_flow_projection)i;
            return 1;
        }
    }
    return 0;
}

fractus_status fractus_graphic_metadata_load_json(
    const char *path,
    fractus_graphic_metadata *metadata)
{
    FILE *file;
    char buffer[4096];
    size_t bytes_read;
    char type_str[64];
    char mode_str[64];
    char eq_str[64];
    char trap_str[64];
    char proj_str[64];

    if (path == NULL || metadata == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        return FRACTUS_STATUS_ERROR;
    }

    bytes_read = fread(buffer, 1, sizeof(buffer) - 1, file);
    fclose(file);
    if (bytes_read == 0u) {
        return FRACTUS_STATUS_ERROR;
    }
    buffer[bytes_read] = '\0';

    memset(metadata, 0, sizeof(*metadata));
    metadata->kind = FRACTUS_GRAPHIC_KIND_UNKNOWN;

    if (!fractus_json_parse_string(buffer, "fractal_type", type_str, sizeof(type_str))) {
        return FRACTUS_STATUS_ERROR;
    }

    fractus_json_parse_uint32(buffer, "width", &metadata->width);
    fractus_json_parse_uint32(buffer, "height", &metadata->height);

    if (strcmp(type_str, "mandelbrot") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_MANDELBROT;
        fractus_json_parse_double(buffer, "xmin", &metadata->params.mandelbrot.xmin);
        fractus_json_parse_double(buffer, "xmax", &metadata->params.mandelbrot.xmax);
        fractus_json_parse_double(buffer, "ymin", &metadata->params.mandelbrot.ymin);
        fractus_json_parse_double(buffer, "ymax", &metadata->params.mandelbrot.ymax);
        fractus_json_parse_uint32(buffer, "max_iterations", &metadata->params.mandelbrot.max_iterations);
        fractus_json_parse_double(buffer, "escape_radius_squared", &metadata->params.mandelbrot.escape_radius_squared);
        fractus_json_parse_uint8(buffer, "inside_color_index", &metadata->params.mandelbrot.inside_color_index);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.mandelbrot.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.mandelbrot.palette_span);
        if (fractus_json_parse_string(buffer, "color_mode", mode_str, sizeof(mode_str))) {
            if (strcmp(mode_str, "smooth") == 0) {
                metadata->params.mandelbrot.color_mode = FRACTUS_MANDELBROT_COLOR_SMOOTH;
            } else {
                metadata->params.mandelbrot.color_mode = FRACTUS_MANDELBROT_COLOR_ESCAPE;
            }
        }
    } else if (strcmp(type_str, "mandelbrot_dem") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_MANDELBROT_DEM;
        fractus_json_parse_double(buffer, "xmin", &metadata->params.mandelbrot_dem.xmin);
        fractus_json_parse_double(buffer, "xmax", &metadata->params.mandelbrot_dem.xmax);
        fractus_json_parse_double(buffer, "ymin", &metadata->params.mandelbrot_dem.ymin);
        fractus_json_parse_double(buffer, "ymax", &metadata->params.mandelbrot_dem.ymax);
        fractus_json_parse_uint32(buffer, "max_iterations", &metadata->params.mandelbrot_dem.max_iterations);
        fractus_json_parse_double(buffer, "escape_radius_squared", &metadata->params.mandelbrot_dem.escape_radius_squared);
        fractus_json_parse_uint8(buffer, "inside_color_index", &metadata->params.mandelbrot_dem.inside_color_index);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.mandelbrot_dem.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.mandelbrot_dem.palette_span);
        if (fractus_json_parse_string(buffer, "color_mode", mode_str, sizeof(mode_str))) {
            if (strcmp(mode_str, "gradient") == 0) {
                metadata->params.mandelbrot_dem.color_mode = FRACTUS_MANDELBROT_DEM_COLOR_GRADIENT;
            } else {
                metadata->params.mandelbrot_dem.color_mode = FRACTUS_MANDELBROT_DEM_COLOR_BOUNDARY;
            }
        }
    } else if (strcmp(type_str, "julia") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_JULIA;
        fractus_json_parse_double(buffer, "xmin", &metadata->params.julia.xmin);
        fractus_json_parse_double(buffer, "xmax", &metadata->params.julia.xmax);
        fractus_json_parse_double(buffer, "ymin", &metadata->params.julia.ymin);
        fractus_json_parse_double(buffer, "ymax", &metadata->params.julia.ymax);
        fractus_json_parse_double(buffer, "constant_real", &metadata->params.julia.constant_real);
        fractus_json_parse_double(buffer, "constant_imag", &metadata->params.julia.constant_imag);
        fractus_json_parse_uint32(buffer, "max_iterations", &metadata->params.julia.max_iterations);
        fractus_json_parse_double(buffer, "escape_radius_squared", &metadata->params.julia.escape_radius_squared);
        fractus_json_parse_uint8(buffer, "inside_color_index", &metadata->params.julia.inside_color_index);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.julia.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.julia.palette_span);
        if (fractus_json_parse_string(buffer, "color_mode", mode_str, sizeof(mode_str))) {
            if (strcmp(mode_str, "smooth") == 0) {
                metadata->params.julia.color_mode = FRACTUS_JULIA_COLOR_SMOOTH;
            } else {
                metadata->params.julia.color_mode = FRACTUS_JULIA_COLOR_ESCAPE;
            }
        }
    } else if (strcmp(type_str, "julia_dem") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_JULIA_DEM;
        fractus_json_parse_double(buffer, "xmin", &metadata->params.julia_dem.xmin);
        fractus_json_parse_double(buffer, "xmax", &metadata->params.julia_dem.xmax);
        fractus_json_parse_double(buffer, "ymin", &metadata->params.julia_dem.ymin);
        fractus_json_parse_double(buffer, "ymax", &metadata->params.julia_dem.ymax);
        fractus_json_parse_double(buffer, "constant_real", &metadata->params.julia_dem.constant_real);
        fractus_json_parse_double(buffer, "constant_imag", &metadata->params.julia_dem.constant_imag);
        fractus_json_parse_uint32(buffer, "max_iterations", &metadata->params.julia_dem.max_iterations);
        fractus_json_parse_double(buffer, "escape_radius_squared", &metadata->params.julia_dem.escape_radius_squared);
        fractus_json_parse_uint8(buffer, "inside_color_index", &metadata->params.julia_dem.inside_color_index);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.julia_dem.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.julia_dem.palette_span);
        if (fractus_json_parse_string(buffer, "color_mode", mode_str, sizeof(mode_str))) {
            if (strcmp(mode_str, "gradient") == 0) {
                metadata->params.julia_dem.color_mode = FRACTUS_JULIA_DEM_COLOR_GRADIENT;
            } else {
                metadata->params.julia_dem.color_mode = FRACTUS_JULIA_DEM_COLOR_BOUNDARY;
            }
        }
    } else if (strcmp(type_str, "biomorph") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_BIOMORPH;
        fractus_json_parse_double(buffer, "xmin", &metadata->params.biomorph.xmin);
        fractus_json_parse_double(buffer, "xmax", &metadata->params.biomorph.xmax);
        fractus_json_parse_double(buffer, "ymin", &metadata->params.biomorph.ymin);
        fractus_json_parse_double(buffer, "ymax", &metadata->params.biomorph.ymax);
        fractus_json_parse_double(buffer, "constant_real", &metadata->params.biomorph.constant_real);
        fractus_json_parse_double(buffer, "constant_imag", &metadata->params.biomorph.constant_imag);
        fractus_json_parse_uint32(buffer, "max_iterations", &metadata->params.biomorph.max_iterations);
        fractus_json_parse_double(buffer, "escape_radius_squared", &metadata->params.biomorph.escape_radius_squared);
        fractus_json_parse_double(buffer, "cutoff", &metadata->params.biomorph.cutoff);
        fractus_json_parse_uint8(buffer, "background_color_index", &metadata->params.biomorph.background_color_index);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.biomorph.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.biomorph.palette_span);
        if (fractus_json_parse_string(buffer, "equation", eq_str, sizeof(eq_str))) {
            if (strcmp(eq_str, "z^3+c") == 0) {
                metadata->params.biomorph.equation = FRACTUS_BIOMORPH_EQ_Z3;
            } else if (strcmp(eq_str, "z^4+c") == 0) {
                metadata->params.biomorph.equation = FRACTUS_BIOMORPH_EQ_Z4;
            } else if (strcmp(eq_str, "z^5+c") == 0) {
                metadata->params.biomorph.equation = FRACTUS_BIOMORPH_EQ_Z5;
            } else if (strcmp(eq_str, "sin(z)+c") == 0) {
                metadata->params.biomorph.equation = FRACTUS_BIOMORPH_EQ_SIN_Z;
            } else if (strcmp(eq_str, "exp(z)+c") == 0) {
                metadata->params.biomorph.equation = FRACTUS_BIOMORPH_EQ_EXP_Z;
            } else {
                metadata->params.biomorph.equation = FRACTUS_BIOMORPH_EQ_Z2;
            }
        }
        if (fractus_json_parse_string(buffer, "trap_mode", trap_str, sizeof(trap_str))) {
            if (strcmp(trap_str, "re_and_im") == 0) {
                metadata->params.biomorph.trap_mode = FRACTUS_BIOMORPH_TRAP_RE_AND_IM;
            } else if (strcmp(trap_str, "solo_re") == 0) {
                metadata->params.biomorph.trap_mode = FRACTUS_BIOMORPH_TRAP_SOLO_RE;
            } else if (strcmp(trap_str, "solo_im") == 0) {
                metadata->params.biomorph.trap_mode = FRACTUS_BIOMORPH_TRAP_SOLO_IM;
            } else {
                metadata->params.biomorph.trap_mode = FRACTUS_BIOMORPH_TRAP_RE_OR_IM;
            }
        }
    } else if (strcmp(type_str, "plasma_rectangular") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_PLASMA_RECTANGULAR;
        fractus_json_parse_uint32(buffer, "seed", &metadata->params.plasma_rectangular.seed);
        fractus_json_parse_int32(buffer, "dispersion", &metadata->params.plasma_rectangular.dispersion);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.plasma_rectangular.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.plasma_rectangular.palette_span);
    } else if (strcmp(type_str, "plasma_fractint") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_PLASMA_FRACTINT;
        fractus_json_parse_uint32(buffer, "seed", &metadata->params.plasma_fractint.seed);
        fractus_json_parse_int32(buffer, "grain", &metadata->params.plasma_fractint.dispersion);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.plasma_fractint.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.plasma_fractint.palette_span);
    } else if (strcmp(type_str, "plasma_circular") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_PLASMA_CIRCULAR;
        fractus_json_parse_uint32(buffer, "seed", &metadata->params.plasma_circular.seed);
        fractus_json_parse_int32(buffer, "circle_count", &metadata->params.plasma_circular.circle_count);
        fractus_json_parse_int32(buffer, "max_radius", &metadata->params.plasma_circular.max_radius);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.plasma_circular.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.plasma_circular.palette_span);
    } else if (strcmp(type_str, "newton") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_NEWTON;
        fractus_newton_params *p = &metadata->params.newton;
        const char *keys[] = {"degree","iterations","tolerance_exponent","color_mode"};
        int32_t *values[] = {&p->degree,&p->iterations,&p->precision,&p->mode};
        for (int i = 0; i < 4; ++i) {
            double v;
            if (!fractus_json_parse_double(buffer,keys[i],&v) || !(v >= 0 && v <= 1000) || floor(v) != v)
                return FRACTUS_STATUS_INVALID_ARGUMENT;
            *values[i] = (int32_t)v;
        }
        if (!fractus_json_parse_string(buffer,"polynomial",eq_str,sizeof eq_str) &&
            !fractus_json_parse_string(buffer,"function",eq_str,sizeof eq_str))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        p->model = 0;
        while (p->model < NEWTON_MODELS && strcmp(eq_str,fractus_newton_equations[p->model])) ++p->model;
        p->c_real = p->c_imag = 0;
        if (!strcmp(eq_str,"sin(z)")) p->model = NEWTON_SINE;
        else if (p->model == NEWTON_MODELS) {
            if (!strcmp(eq_str,"z^n-1")) p->model = NEWTON_POWER;
            else if (!strcmp(eq_str,"z^3-2z+2")) p->model = NEWTON_CUBIC;
            else if (!strcmp(eq_str,"z^6+z^3-1")) p->model = NEWTON_SEXTIC;
            else if (!strcmp(eq_str,"z^8+15z^4-16")) p->model = NEWTON_OCTIC;
            else if (!strcmp(eq_str,"z^5-3iz^3-(5+2i)z^2+3z+1")) p->model = NEWTON_COMPLEX;
            else if (!strcmp(eq_str,"sin(z)-1")) p->model = NEWTON_SINE;
            else if (!strcmp(eq_str,"cosh(z)-1")) p->model = NEWTON_COSH;
            else if (!strcmp(eq_str,"z^n*sin(z)-1")) p->model = NEWTON_POWER_SINE;
            else return FRACTUS_STATUS_INVALID_ARGUMENT;
            p->c_real = (p->model == NEWTON_SINE || p->model == NEWTON_COSH) ? 1 :
                fractus_newton_default_constant(p->model);
        } else if (!fractus_json_parse_double(buffer,"c_real",&p->c_real) ||
             !fractus_json_parse_double(buffer,"c_imag",&p->c_imag)) return FRACTUS_STATUS_INVALID_ARGUMENT;
        p->a_real = 1;
        p->a_imag = 0;
        if (strstr(buffer,"\"a_real\"") || strstr(buffer,"\"a_imag\"")) {
            if (!fractus_json_parse_double(buffer,"a_real",&p->a_real) ||
                !fractus_json_parse_double(buffer,"a_imag",&p->a_imag)) return FRACTUS_STATUS_INVALID_ARGUMENT;
        }
        p->escape_radius = 10;
        if (p->mode == NEWTON_ESCAPE && !fractus_json_parse_double(buffer,"escape_radius",&p->escape_radius))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        if (!load_attractor_window(buffer,&p->window) || !fractus_newton_valid(p))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
    } else if (strcmp(type_str, "fern") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_FERN;
        fractus_fern_params *p = &metadata->params.fern;
        const char *keys[] = {"model","exponent","seed","bend","width_percent","color_mode","initial_angle"};
        int32_t *values[] = {&p->model,&p->exponent,&p->seed,&p->bend,&p->width_percent,&p->palette,&p->angle};
        p->angle = 90; /* Drawings saved before orientation was configurable. */
        int count = strstr(buffer,"\"initial_angle\"") ? 7 : 6;
        for (int i = 0; i < count; ++i) {
            double v;
            if (!fractus_json_parse_double(buffer,keys[i],&v) || !(v >= -100 && v <= 999999) || floor(v) != v)
                return FRACTUS_STATUS_INVALID_ARGUMENT;
            *values[i] = (int32_t)v;
        }
        if (!load_attractor_window(buffer,&p->window) || !fractus_fern_valid(p))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
    } else if (strcmp(type_str, "honda") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_HONDA;
        fractus_honda_params *p = &metadata->params.honda;
        const char *keys[] = {"model","level","trunk_width","variation","seed","natural_palette"};
        int32_t *values[] = {&p->model,&p->level,&p->width,&p->variation,&p->seed,&p->palette};
        for (int i = 0; i < 6; ++i) {
            double v;
            if (!fractus_json_parse_double(buffer,keys[i],&v) || !(v >= 0 && v <= 999999) || floor(v) != v)
                return FRACTUS_STATUS_INVALID_ARGUMENT;
            *values[i] = (int32_t)v;
        }
        const char *names[] = {"ratio1","ratio2","angle1","angle2","divergence","rot_x","rot_y","rot_z"};
        double *numbers[] = {p->ratio,p->ratio+1,p->angle,p->angle+1,&p->divergence,
            p->rotation,p->rotation+1,p->rotation+2};
        for (int i = 0; i < 8; ++i)
            if (!fractus_json_parse_double(buffer,names[i],numbers[i])) return FRACTUS_STATUS_INVALID_ARGUMENT;
        p->projection = p->model >= HONDA_MONOPODIAL ? FRACTUS_FLOW_PROJECTION_CUSTOM : FRACTUS_FLOW_PROJECTION_XY;
        if (strstr(buffer,"\"projection\"") && !read_projection(buffer, &p->projection))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        p->season_phase = 0;
        if (strstr(buffer,"\"season_phase\"") && !fractus_json_parse_double(buffer,"season_phase",&p->season_phase))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        /* Older drawings always contained a finished tree without leaves. */
        double leaves = 0;
        p->growth = 1;
        if ((strstr(buffer,"\"leaves\"") && !fractus_json_parse_double(buffer,"leaves",&leaves)) ||
            (leaves != 0 && leaves != 1) ||
            (strstr(buffer,"\"growth\"") && !fractus_json_parse_double(buffer,"growth",&p->growth)))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        p->leaves = (int32_t)leaves;
        /* Legacy flags 0/1 correspond to Fractus/summer and bare/lanceolate. */
        if (p->palette > 1) return FRACTUS_STATUS_INVALID_ARGUMENT;
        p->branching = 100;
        p->termination = 0;
        const char *styles[] = {"color_mode","leaf_shape","branching","termination"};
        int32_t *dest[] = {&p->palette,&p->leaves,&p->branching,&p->termination};
        for (int i = 0; i < 4; ++i) {
            double v;
            if (fractus_json_parse_double(buffer,styles[i],&v)) {
                if (!(v >= 0 && v <= INT32_MAX) || floor(v) != v) return FRACTUS_STATUS_INVALID_ARGUMENT;
                *dest[i] = (int32_t)v;
            }
        }
        if (!load_attractor_window(buffer,&p->window) || !fractus_honda_valid(p))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
    } else if (strcmp(type_str, "mountains") == 0) {
        metadata->kind = FRACTUS_GRAPHIC_KIND_MOUNTAINS;
        fractus_mountain_params *p = &metadata->params.mountains;
        const char *keys[] = {"seed","level","sea","snow","terrain_mode","natural_palette"};
        int32_t *values[] = {&p->seed,&p->level,&p->sea,&p->snow,&p->mode,&p->natural};
        for (int i = 0; i < 6; ++i) {
            double v;
            if (!fractus_json_parse_double(buffer, keys[i], &v) || !(v >= 0 && v <= 999999) || floor(v) != v)
                return FRACTUS_STATUS_INVALID_ARGUMENT;
            *values[i] = (int32_t)v;
        }
        p->projection = p->mode == FRACTUS_TERRAIN_MAP ? FRACTUS_FLOW_PROJECTION_XY : FRACTUS_FLOW_PROJECTION_CUSTOM;
        if (strstr(buffer,"\"projection\"") && !read_projection(buffer, &p->projection))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        if (!fractus_json_parse_double(buffer,"roughness",&p->roughness) ||
            !fractus_json_parse_double(buffer,"height_scale",&p->height) ||
            !fractus_json_parse_double(buffer,"rot_x",&p->angles[0]) ||
            !fractus_json_parse_double(buffer,"rot_y",&p->angles[1]) ||
            !fractus_json_parse_double(buffer,"rot_z",&p->angles[2]) ||
            !load_attractor_window(buffer,&p->window) || !fractus_mountain_valid(p))
            return FRACTUS_STATUS_INVALID_ARGUMENT;
    } else if (strcmp(type_str, "koch_snowflake") == 0 || strcmp(type_str, "sierpinski_triangle") == 0 ||
               strcmp(type_str, "hilbert_3d") == 0 ||
               strcmp(type_str, "levy_c") == 0 ||
               strcmp(type_str, "gosper") == 0 ||
               strcmp(type_str, "hilbert_2d") == 0 ||
               strcmp(type_str, "peano") == 0 ||
               strcmp(type_str, "heighway_dragon") == 0 || strcmp(type_str, "sierpinski_carpet") == 0) {
        int maximum;
        if (strcmp(type_str, "hilbert_3d") == 0) {
            metadata->kind = FRACTUS_GRAPHIC_KIND_HILBERT_3D;
            maximum = FRACTUS_HILBERT_3D_MAX_LEVEL;
        } else if (strcmp(type_str, "levy_c") == 0) {
            metadata->kind = FRACTUS_GRAPHIC_KIND_LEVY_C;
            maximum = FRACTUS_LEVY_MAX_LEVEL;
        } else if (strcmp(type_str, "gosper") == 0) {
            metadata->kind = FRACTUS_GRAPHIC_KIND_GOSPER;
            maximum = FRACTUS_GOSPER_MAX_LEVEL;
        } else if (strcmp(type_str, "hilbert_2d") == 0) {
            metadata->kind = FRACTUS_GRAPHIC_KIND_HILBERT_2D;
            maximum = FRACTUS_HILBERT_2D_MAX_LEVEL;
        } else if (strcmp(type_str, "peano") == 0) {
            metadata->kind = FRACTUS_GRAPHIC_KIND_PEANO;
            maximum = FRACTUS_PEANO_MAX_LEVEL;
        } else if (strcmp(type_str, "heighway_dragon") == 0) {
            metadata->kind = FRACTUS_GRAPHIC_KIND_HEIGHWAY_DRAGON;
            maximum = FRACTUS_DRAGON_MAX_LEVEL;
        } else if (strcmp(type_str, "sierpinski_carpet") == 0) {
            metadata->kind = FRACTUS_GRAPHIC_KIND_SIERPINSKI_CARPET;
            maximum = FRACTUS_CARPET_MAX_LEVEL;
        } else if (strcmp(type_str, "sierpinski_triangle") == 0) {
            metadata->kind = FRACTUS_GRAPHIC_KIND_SIERPINSKI_TRIANGLE;
            maximum = FRACTUS_TRIANGLE_MAX_LEVEL;
        } else {
            metadata->kind = FRACTUS_GRAPHIC_KIND_KOCH;
            maximum = FRACTUS_KOCH_MAX_LEVEL;
        }
        double level, width;
        fractus_curve_params *p = &metadata->params.curve;
        if (!fractus_json_parse_double(buffer, "level", &level) ||
            !fractus_json_parse_double(buffer, "line_width", &width) ||
            !(level >= 1 && level <= maximum && floor(level) == level) ||
            !(width >= 1 && width <= FRACTUS_CURVE_MAX_WIDTH && floor(width) == width) ||
            !load_attractor_window(buffer, &p->window)) return FRACTUS_STATUS_INVALID_ARGUMENT;
        p->level = (int32_t)level;
        p->width = (int32_t)width;
        p->projection = FRACTUS_FLOW_PROJECTION_XY;
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_HILBERT_3D) {
            if (!read_projection(buffer, &p->projection)) return FRACTUS_STATUS_INVALID_ARGUMENT;
            const char *keys[] = {"rot_x", "rot_y", "rot_z"};
            for (int i = 0; i < 3; ++i) {
                if (!fractus_json_parse_double(buffer, keys[i], &p->angles[i]) ||
                    !(fabs(p->angles[i]) <= 180)) return FRACTUS_STATUS_INVALID_ARGUMENT;
            }
        }
    } else if (strcmp(type_str, "henon") == 0 || strcmp(type_str, "ikeda") == 0 || strcmp(type_str, "gumowski_mira") == 0 ||
               strcmp(type_str, "peter_de_jong") == 0 || strcmp(type_str, "duffing") == 0 ||
               strcmp(type_str, "field_golubitsky") == 0 || strcmp(type_str, "svensson") == 0 || strcmp(type_str, "lozi") == 0 ||
               strcmp(type_str, "pickover") == 0 || strcmp(type_str, "tinkerbell") == 0) {
        int tinkerbell = strcmp(type_str, "tinkerbell") == 0;
        int lozi = strcmp(type_str, "lozi") == 0;
        int duffing = strcmp(type_str, "duffing") == 0;
        int icon = strcmp(type_str, "field_golubitsky") == 0;
        int svensson = strcmp(type_str, "svensson") == 0;
        int pickover = strcmp(type_str, "pickover") == 0;
        int dj = strcmp(type_str, "peter_de_jong") == 0;
        int gm = strcmp(type_str, "gumowski_mira") == 0;
        int ikeda = strcmp(type_str, "ikeda") == 0;
        fractus_attractor_2d_params *p = &metadata->params.map;
        p->kind = icon ? FRACTUS_MAP_FIELD_GOLUBITSKY : duffing ? FRACTUS_MAP_DUFFING : lozi ? FRACTUS_MAP_LOZI : svensson ? FRACTUS_MAP_SVENSSON :
            tinkerbell ? FRACTUS_MAP_TINKERBELL : pickover ? FRACTUS_MAP_PICKOVER : dj ? FRACTUS_MAP_PETER_DE_JONG : gm ? FRACTUS_MAP_GUMOWSKI_MIRA : ikeda ? FRACTUS_MAP_IKEDA : FRACTUS_MAP_HENON;
        if (duffing) {
            /* Older drawings always used the zero-phase section. */
            char mode[32];
            if (strstr(buffer, "\"representation\"")) {
                if (!fractus_json_parse_string(buffer, "representation", mode, sizeof(mode)) ||
                    (strcmp(mode, "poincare") && strcmp(mode, "continuous")))
                    return FRACTUS_STATUS_INVALID_ARGUMENT;
                p->continuous = strcmp(mode, "continuous") == 0;
            }
            if (strstr(buffer, "\"phase_deg\"") && !fractus_json_parse_double(buffer, "phase_deg", &p->phase_deg))
                return FRACTUS_STATUS_INVALID_ARGUMENT;
        }
        if (icon) {
            double order;
            if (!fractus_json_parse_double(buffer, "omega", &p->omega) ||
                !fractus_json_parse_double(buffer, "symmetry", &order) ||
                !(order >= FRACTUS_ICON_MIN_ORDER && order <= FRACTUS_ICON_MAX_ORDER && floor(order) == order))
                return FRACTUS_STATUS_INVALID_ARGUMENT;
            p->symmetry = (int32_t)order;
        }
        double burn_in, iterations, offset, span;
        if ((fractus_map_has_at_least_four_coefficients(p->kind) && (!fractus_json_parse_double(buffer, "c", &p->c) ||
                    !fractus_json_parse_double(buffer, "d", &p->d))) ||
            (gm && !fractus_json_parse_double(buffer, "mu", &p->mu)) ||
            !fractus_json_parse_double(buffer, ikeda ? "u" : "a", &p->a) ||
            !fractus_json_parse_double(buffer, ikeda ? "phase" : "b", &p->b) ||
            !fractus_json_parse_double(buffer, "x0", &p->x0) ||
            !fractus_json_parse_double(buffer, "y0", &p->y0) ||
            !fractus_json_parse_double(buffer, "burn_in", &burn_in) ||
            !fractus_json_parse_double(buffer, "iterations", &iterations) ||
            !fractus_json_parse_double(buffer, "palette_offset", &offset) ||
            !fractus_json_parse_double(buffer, "palette_span", &span) ||
            !(burn_in >= 0 && burn_in <= FRACTUS_MAP_MAX_BURN_IN && floor(burn_in) == burn_in) ||
            !(iterations >= 1 && iterations <= FRACTUS_MAP_MAX_STEPS && floor(iterations) == iterations) ||
            !(offset >= 0 && offset < 256 && floor(offset) == offset) ||
            !(span >= 1 && span <= 256 && floor(span) == span)) {
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        }
        p->burn_in = (uint32_t)burn_in;
        p->iterations = (uint64_t)iterations;
        p->palette_offset = (uint16_t)offset;
        p->palette_span = (uint16_t)span;
        if (!load_attractor_window(buffer, &p->window) || !fractus_map_valid(p)) {
            return FRACTUS_STATUS_INVALID_ARGUMENT;
        }
        metadata->kind = map_graphic_kind(p->kind);
    } else if (strcmp(type_str, "dadras") == 0 || strcmp(type_str, "chen") == 0 || strcmp(type_str, "lorenz") == 0 || strcmp(type_str, "rossler") == 0 || strcmp(type_str, "aizawa") == 0 || strcmp(type_str, "thomas") == 0 ||
               strcmp(type_str, "sprott_f") == 0 || strcmp(type_str, "halvorsen") == 0 || strcmp(type_str, "chua") == 0 || strcmp(type_str, "duffing_3d") == 0) {
        int duffing_3d = strcmp(type_str, "duffing_3d") == 0;
        int chua = strcmp(type_str, "chua") == 0;
        int sprott_f = strcmp(type_str, "sprott_f") == 0;
        int halvorsen = strcmp(type_str, "halvorsen") == 0;
        int thomas = strcmp(type_str, "thomas") == 0;
        int aizawa = strcmp(type_str, "aizawa") == 0;
        int dadras = strcmp(type_str, "dadras") == 0;
        int chen = strcmp(type_str, "chen") == 0;
        int rossler = strcmp(type_str, "rossler") == 0;
        metadata->kind = duffing_3d ? FRACTUS_GRAPHIC_KIND_DUFFING_3D :
            chua ? FRACTUS_GRAPHIC_KIND_CHUA : sprott_f ? FRACTUS_GRAPHIC_KIND_SPROTT_F : halvorsen ? FRACTUS_GRAPHIC_KIND_HALVORSEN :
            thomas ? FRACTUS_GRAPHIC_KIND_THOMAS : aizawa ? FRACTUS_GRAPHIC_KIND_AIZAWA : dadras ? FRACTUS_GRAPHIC_KIND_DADRAS : chen ? FRACTUS_GRAPHIC_KIND_CHEN : rossler ? FRACTUS_GRAPHIC_KIND_ROSSLER : FRACTUS_GRAPHIC_KIND_LORENZ;
        metadata->params.flow.kind = duffing_3d ? FRACTUS_FLOW_DUFFING :
            chua ? FRACTUS_FLOW_CHUA : sprott_f ? FRACTUS_FLOW_SPROTT_F : halvorsen ? FRACTUS_FLOW_HALVORSEN :
            thomas ? FRACTUS_FLOW_THOMAS : aizawa ? FRACTUS_FLOW_AIZAWA : dadras ? FRACTUS_FLOW_DADRAS : chen ? FRACTUS_FLOW_CHEN : rossler ? FRACTUS_FLOW_ROSSLER : FRACTUS_FLOW_LORENZ;
        if (aizawa && (!fractus_json_parse_double(buffer, "d", &metadata->params.flow.d) ||
            !fractus_json_parse_double(buffer, "e", &metadata->params.flow.e) ||
            !fractus_json_parse_double(buffer, "f", &metadata->params.flow.f))) return FRACTUS_STATUS_INVALID_ARGUMENT;
        if (!load_attractor_window(buffer, &metadata->params.flow.window)) return FRACTUS_STATUS_INVALID_ARGUMENT;
        if (dadras) {
            fractus_attractor_3d_params *p = &metadata->params.flow;
            double *values[] = {&p->sigma, &p->rho, &p->beta, &p->d, &p->e};
            const char *keys[] = {"a", "b", "c", "d", "e"};
            for (int i = 0; i < 5; ++i)
                if (!fractus_json_parse_double(buffer, keys[i], values[i]) ||
                    !(*values[i] >= -10 && *values[i] <= 10)) return FRACTUS_STATUS_INVALID_ARGUMENT;
        } else if (duffing_3d) {
            fractus_attractor_3d_params *p = &metadata->params.flow;
            if (!fractus_json_parse_double(buffer, "a", &p->sigma) ||
                !fractus_json_parse_double(buffer, "b", &p->rho) ||
                !fractus_json_parse_double(buffer, "c", &p->beta) ||
                !fractus_json_parse_double(buffer, "d", &p->d) ||
                !fractus_json_parse_double(buffer, "phase_deg", &p->e) ||
                !(p->sigma >= 0 && p->sigma <= 1 && p->rho >= 0 && p->rho <= 2 &&
                  p->beta >= 0.5 && p->beta <= 2 && p->d >= -2 && p->d <= 2 &&
                  p->e >= 0 && p->e <= 360)) return FRACTUS_STATUS_INVALID_ARGUMENT;
        } else if (chua) {
            if (!fractus_json_parse_double(buffer, "alpha", &metadata->params.flow.sigma) ||
                !fractus_json_parse_double(buffer, "beta", &metadata->params.flow.rho))
                return FRACTUS_STATUS_INVALID_ARGUMENT;
        } else if (halvorsen || sprott_f) {
            if (!fractus_json_parse_double(buffer, "a", &metadata->params.flow.sigma) ||
                (sprott_f && !(metadata->params.flow.sigma >= 0.10 && metadata->params.flow.sigma <= 0.51)))
                return FRACTUS_STATUS_INVALID_ARGUMENT;
        } else if (thomas) {
            if (!fractus_json_parse_double(buffer, "b", &metadata->params.flow.rho))
                return FRACTUS_STATUS_ERROR;
        } else {
            fractus_json_parse_double(buffer, (chen || rossler || aizawa) ? "a" : "sigma", &metadata->params.flow.sigma);
            fractus_json_parse_double(buffer, (chen || rossler || aizawa) ? "b" : "rho", &metadata->params.flow.rho);
            fractus_json_parse_double(buffer, (chen || rossler || aizawa) ? "c" : "beta", &metadata->params.flow.beta);
        }
        fractus_json_parse_double(buffer, "dt", &metadata->params.flow.dt);
        fractus_json_parse_uint32(buffer, "iterations", &metadata->params.flow.iterations);
        if (fractus_json_parse_string(buffer, "projection", proj_str, sizeof(proj_str))) {
            if (strcmp(proj_str, "xy") == 0) {
                metadata->params.flow.projection = FRACTUS_FLOW_PROJECTION_XY;
            } else if (strcmp(proj_str, "yz") == 0) {
                metadata->params.flow.projection = FRACTUS_FLOW_PROJECTION_YZ;
            } else if (strcmp(proj_str, "custom") == 0) {
                metadata->params.flow.projection = FRACTUS_FLOW_PROJECTION_CUSTOM;
            } else {
                metadata->params.flow.projection = FRACTUS_FLOW_PROJECTION_XZ;
            }
        }
        fractus_json_parse_double(buffer, "rot_x", &metadata->params.flow.rot_x);
        fractus_json_parse_double(buffer, "rot_y", &metadata->params.flow.rot_y);
        fractus_json_parse_double(buffer, "rot_z", &metadata->params.flow.rot_z);
        fractus_json_parse_uint16(buffer, "palette_offset", &metadata->params.flow.palette_offset);
        fractus_json_parse_uint16(buffer, "palette_span", &metadata->params.flow.palette_span);
    }

    return FRACTUS_STATUS_OK;
}
