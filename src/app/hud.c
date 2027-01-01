#include "app/zoom.h"
#include "app/honda.h"
#include "app/ferns.h"
#include "app/newton.h"
#include "app/attractor_view.h"
#include "app/app.h"
#include "app/commons.h"
#include "app/config.h"
#include "app/files.h"
#include "app/fractal.h"

#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "app/hud.h"
#include "app/display.h"

static int fractus_app_plane_coordinate_digits(
    double span_x,
    double span_y,
    double plane_x,
    double plane_y,
    uint32_t width,
    uint32_t height)
{
    double step_x;
    double step_y;
    double step;
    double scale;
    double decades;
    int digits;

    if (width < 2u || height < 2u) {
        return 12;
    }

    step_x = span_x / (double)(width - 1u);
    step_y = span_y / (double)(height - 1u);
    step = step_x;
    if (step_y > 0.0 && (!(step > 0.0) || step_y < step)) {
        step = step_y;
    }
    if (!(step > 0.0)) {
        return 22;
    }

    scale = fabs(plane_x);
    if (fabs(plane_y) > scale) {
        scale = fabs(plane_y);
    }
    if (scale < 1.0) {
        scale = 1.0;
    }

    decades = log10(scale / step);
    if (!(decades > 11.0)) {
        return 12;
    }

    digits = (int)ceil(decades) + 1;
    if (digits < 12) {
        digits = 12;
    }
    if (digits > 22) {
        digits = 22;
    }
    return digits;
}

static void fractus_app_set_hud_plane(
    fractus_app_drawing_hud *hud,
    double xmin,
    double xmax,
    double ymin,
    double ymax,
    double reference_span,
    int on_image,
    uint32_t pixel_x,
    uint32_t pixel_y,
    uint32_t width,
    uint32_t height,
    const fractus_hp_window *precise)
{
    fractus_hp_window window = {0};
    double span_x;
    double span_y;

    if (hud == NULL) {
        return;
    }

    if (precise != NULL) {
        window = *precise;
    }
    fractus_hp_window_adopt_doubles(&window, xmin, xmax, ymin, ymax);
    if (window.valid && fractus_hp_window_spans_positive(&window)) {
        span_x = fractus_hp_to_double(fractus_hp_sub(window.xmax, window.xmin));
        span_y = fractus_hp_to_double(fractus_hp_sub(window.ymax, window.ymin));
    } else {
        span_x = xmax - xmin;
        span_y = ymax - ymin;
    }
    if (!(span_x > 0.0) || !(span_y > 0.0) || !(reference_span > 0.0)) {
        return;
    }

    hud->has_zoom = 1;
    hud->zoom = fractus_plane_zoom_level(reference_span, span_x);
    if (on_image) {
        fractus_hp real_part;
        fractus_hp imag_part;
        if (window.valid &&
            fractus_hp_plane_pixel(&window, width, height, pixel_x, pixel_y, &real_part, &imag_part)) {
            int digits;

            hud->plane_x = fractus_hp_to_double(real_part);
            hud->plane_y = fractus_hp_to_double(imag_part);
            hud->plane_x_text[0] = '\0';
            hud->plane_y_text[0] = '\0';
            hud->has_plane_point = 1;
            digits = fractus_app_plane_coordinate_digits(
                span_x, span_y, hud->plane_x, hud->plane_y, width, height);
            if (digits > 12 &&
                (fractus_hp_format(real_part, digits, hud->plane_x_text, sizeof(hud->plane_x_text)) != 0 ||
                 fractus_hp_format(imag_part, digits, hud->plane_y_text, sizeof(hud->plane_y_text)) != 0)) {
                hud->plane_x_text[0] = '\0';
                hud->plane_y_text[0] = '\0';
            }
        } else if (fractus_plane_point_from_pixel(
                       xmin, xmax, ymin, ymax, width, height, pixel_x, pixel_y, &hud->plane_x, &hud->plane_y)) {
            hud->has_plane_point = 1;
        }
    }
}

void fractus_app_fill_drawing_hud(
    fractus_app_view view,
    const fractus_platform_context *platform,
    const fractus_framebuffer *drawing,
    const fractus_ui_context *ui,
    const fractus_mandelbrot_params *mandelbrot,
    const fractus_mandelbrot_dem_params *mandelbrot_dem,
    const fractus_julia_params *julia,
    const fractus_julia_dem_params *julia_dem,
    const fractus_biomorph_params *biomorph,
    const fractus_plasma_params *plasma_rectangular,
    const fractus_plasma_circular_params *plasma_circular,
    const fractus_attractor_3d_params *flow,
    const fractus_graphic_metadata *loaded_metadata,
    int has_loaded_metadata,
    uint32_t render_ms,
    int has_render_time,
    double fps,
    fractus_app_drawing_hud *hud)
{
    fractus_point_i32 pixel = {0, 0};
    int on_image = 0;
    uint8_t color_index = 0u;

    if (hud == NULL) {
        return;
    }

    (void)plasma_rectangular;
    (void)plasma_circular;
    (void)flow;

    memset(hud, 0, sizeof(*hud));
    hud->fps = fps;
    hud->render_ms = render_ms;
    hud->has_render_time = has_render_time;

    if (platform != NULL && drawing != NULL && ui != NULL &&
        fractus_app_map_drawing_window_point(platform, drawing, ui->pointer_position, &pixel)) {
        on_image = 1;
        if (fractus_graphics_get_pixel(drawing, pixel.x, pixel.y, &color_index) == FRACTUS_STATUS_OK) {
            hud->has_color = 1;
            hud->color_index = color_index;
            hud->color_r = drawing->palette.entries[color_index].r;
            hud->color_g = drawing->palette.entries[color_index].g;
            hud->color_b = drawing->palette.entries[color_index].b;
        }
    }

    if (drawing == NULL) {
        return;
    }

    switch (view) {
    case FRACTUS_APP_VIEW_MANDELBROT:
        if (mandelbrot != NULL) {
            fractus_app_set_hud_plane(
                hud, mandelbrot->xmin, mandelbrot->xmax, mandelbrot->ymin, mandelbrot->ymax,
                FRACTUS_PLANE_MANDELBROT_REFERENCE_SPAN,
                on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                &mandelbrot->precise);
        }
        break;
    case FRACTUS_APP_VIEW_MANDELBROT_DEM:
        if (mandelbrot_dem != NULL) {
            fractus_app_set_hud_plane(
                hud, mandelbrot_dem->xmin, mandelbrot_dem->xmax, mandelbrot_dem->ymin, mandelbrot_dem->ymax,
                FRACTUS_PLANE_MANDELBROT_REFERENCE_SPAN,
                on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                &mandelbrot_dem->precise);
        }
        break;
    case FRACTUS_APP_VIEW_JULIA:
        if (julia != NULL) {
            fractus_app_set_hud_plane(
                hud, julia->xmin, julia->xmax, julia->ymin, julia->ymax,
                FRACTUS_PLANE_JULIA_REFERENCE_SPAN,
                on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                &julia->precise);
        }
        break;
    case FRACTUS_APP_VIEW_JULIA_DEM:
        if (julia_dem != NULL) {
            fractus_app_set_hud_plane(
                hud, julia_dem->xmin, julia_dem->xmax, julia_dem->ymin, julia_dem->ymax,
                FRACTUS_PLANE_JULIA_REFERENCE_SPAN,
                on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                &julia_dem->precise);
        }
        break;
    case FRACTUS_APP_VIEW_BIOMORPH:
        if (biomorph != NULL) {
            fractus_app_set_hud_plane(
                hud, biomorph->xmin, biomorph->xmax, biomorph->ymin, biomorph->ymax,
                FRACTUS_PLANE_BIOMORPH_REFERENCE_SPAN,
                on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                &biomorph->precise);
        }
        break;
    case FRACTUS_APP_VIEW_PLASMA_RECTANGULAR:
    case FRACTUS_APP_VIEW_PLASMA_FRACTINT:
    case FRACTUS_APP_VIEW_PLASMA_CIRCULAR:
    case FRACTUS_APP_VIEW_NEWTON:
    case FRACTUS_APP_VIEW_FERN:
    case FRACTUS_APP_VIEW_HONDA:
    case FRACTUS_APP_VIEW_MOUNTAINS:
    case FRACTUS_APP_VIEW_CURVE:
    case FRACTUS_APP_VIEW_ATTRACTOR_2D:
    case FRACTUS_APP_VIEW_ATTRACTOR_3D:
        break;
    case FRACTUS_APP_VIEW_GRAPHIC:
        if (has_loaded_metadata && loaded_metadata != NULL) {
            switch (loaded_metadata->kind) {
            case FRACTUS_GRAPHIC_KIND_MANDELBROT:
                fractus_app_set_hud_plane(
                    hud,
                    loaded_metadata->params.mandelbrot.xmin,
                    loaded_metadata->params.mandelbrot.xmax,
                    loaded_metadata->params.mandelbrot.ymin,
                    loaded_metadata->params.mandelbrot.ymax,
                    FRACTUS_PLANE_MANDELBROT_REFERENCE_SPAN,
                    on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                    &loaded_metadata->params.mandelbrot.precise);
                break;
            case FRACTUS_GRAPHIC_KIND_MANDELBROT_DEM:
                fractus_app_set_hud_plane(
                    hud,
                    loaded_metadata->params.mandelbrot_dem.xmin,
                    loaded_metadata->params.mandelbrot_dem.xmax,
                    loaded_metadata->params.mandelbrot_dem.ymin,
                    loaded_metadata->params.mandelbrot_dem.ymax,
                    FRACTUS_PLANE_MANDELBROT_REFERENCE_SPAN,
                    on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                    &loaded_metadata->params.mandelbrot_dem.precise);
                break;
            case FRACTUS_GRAPHIC_KIND_JULIA:
                fractus_app_set_hud_plane(
                    hud,
                    loaded_metadata->params.julia.xmin,
                    loaded_metadata->params.julia.xmax,
                    loaded_metadata->params.julia.ymin,
                    loaded_metadata->params.julia.ymax,
                    FRACTUS_PLANE_JULIA_REFERENCE_SPAN,
                    on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                    &loaded_metadata->params.julia.precise);
                break;
            case FRACTUS_GRAPHIC_KIND_JULIA_DEM:
                fractus_app_set_hud_plane(
                    hud,
                    loaded_metadata->params.julia_dem.xmin,
                    loaded_metadata->params.julia_dem.xmax,
                    loaded_metadata->params.julia_dem.ymin,
                    loaded_metadata->params.julia_dem.ymax,
                    FRACTUS_PLANE_JULIA_REFERENCE_SPAN,
                    on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                    &loaded_metadata->params.julia_dem.precise);
                break;
            case FRACTUS_GRAPHIC_KIND_BIOMORPH:
                fractus_app_set_hud_plane(
                    hud,
                    loaded_metadata->params.biomorph.xmin,
                    loaded_metadata->params.biomorph.xmax,
                    loaded_metadata->params.biomorph.ymin,
                    loaded_metadata->params.biomorph.ymax,
                    FRACTUS_PLANE_BIOMORPH_REFERENCE_SPAN,
                    on_image, (uint32_t)pixel.x, (uint32_t)pixel.y, drawing->size.width, drawing->size.height,
                    &loaded_metadata->params.biomorph.precise);
                break;
            case FRACTUS_GRAPHIC_KIND_PLASMA_RECTANGULAR:
            case FRACTUS_GRAPHIC_KIND_PLASMA_FRACTINT:
            case FRACTUS_GRAPHIC_KIND_PLASMA_CIRCULAR:
            case FRACTUS_GRAPHIC_KIND_NEWTON:
            case FRACTUS_GRAPHIC_KIND_FERN:
            case FRACTUS_GRAPHIC_KIND_HONDA:
            case FRACTUS_GRAPHIC_KIND_MOUNTAINS:
            case FRACTUS_GRAPHIC_KIND_HILBERT_3D:
            case FRACTUS_GRAPHIC_KIND_LEVY_C:
            case FRACTUS_GRAPHIC_KIND_GOSPER:
            case FRACTUS_GRAPHIC_KIND_HILBERT_2D:
            case FRACTUS_GRAPHIC_KIND_PEANO:
            case FRACTUS_GRAPHIC_KIND_HEIGHWAY_DRAGON:
            case FRACTUS_GRAPHIC_KIND_SIERPINSKI_CARPET:
            case FRACTUS_GRAPHIC_KIND_SIERPINSKI_TRIANGLE:
            case FRACTUS_GRAPHIC_KIND_KOCH:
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
            case FRACTUS_GRAPHIC_KIND_UNKNOWN:
            default:
                break;
            }
        }
        break;
    default:
        break;
    }
}

static void fractus_app_format_zoom(double zoom, char *buffer, size_t buffer_size)
{
    if (buffer == NULL || buffer_size == 0u) {
        return;
    }

    if (zoom >= 1000000.0 || (zoom > 0.0 && zoom < 0.01)) {
        (void)snprintf(buffer, buffer_size, "Zoom %.6gx", zoom);
    } else {
        (void)snprintf(buffer, buffer_size, "Zoom %.2fx", zoom);
    }
}

fractus_status fractus_app_draw_drawing_hud(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_app_drawing_hud *hud)
{
    char line_one[192];
    char line_two[192];
    char zoom_text[48];
    char render_text[32];
    char fps_text[24];
    char index_text[48];
    uint32_t scale;
    int32_t text_height;
    int32_t pad;
    int32_t gap;
    int32_t bar_height;
    int32_t line_step;
    int32_t swatch;
    fractus_font_kind font;

    if (framebuffer == NULL || fonts == NULL || hud == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (framebuffer->size.height < 32u || framebuffer->size.width < 64u) {
        return FRACTUS_STATUS_OK;
    }

    scale = fractus_app_drawing_text_scale(framebuffer->size.height);
    font = (framebuffer->size.width <= 1024u) ? FRACTUS_FONT_SMALL : FRACTUS_FONT_ARIAL;
    if (fractus_font_measure_text(fonts, font, "X", NULL, &text_height) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    text_height *= (int32_t)scale;
    pad = (int32_t)(6u * scale);
    gap = (int32_t)(3u * scale);
    line_step = text_height + gap;
    bar_height = pad + line_step + text_height + pad;
    if (bar_height < 24) {
        bar_height = 24;
    }
    if ((uint32_t)bar_height >= framebuffer->size.height) {
        return FRACTUS_STATUS_OK;
    }

    if (hud->has_plane_point && hud->plane_x_text[0] != '\0' && hud->plane_y_text[0] != '\0') {
        (void)snprintf(line_one, sizeof(line_one), "X %s   Y %s", hud->plane_x_text, hud->plane_y_text);
    } else if (hud->has_plane_point) {
        (void)snprintf(line_one, sizeof(line_one), "X %.12g   Y %.12g", hud->plane_x, hud->plane_y);
    } else {
        (void)snprintf(line_one, sizeof(line_one), "X --   Y --");
    }

    if (hud->has_zoom && hud->zoom > 0.0) {
        fractus_app_format_zoom(hud->zoom, zoom_text, sizeof(zoom_text));
    } else {
        (void)snprintf(zoom_text, sizeof(zoom_text), "Zoom --");
    }

    if (hud->has_render_time) {
        (void)snprintf(render_text, sizeof(render_text), "Calculo %u ms", (unsigned)hud->render_ms);
    } else {
        (void)snprintf(render_text, sizeof(render_text), "Calculo --");
    }

    if (hud->fps > 0.0) {
        (void)snprintf(fps_text, sizeof(fps_text), "%.0f fps", hud->fps);
    } else {
        (void)snprintf(fps_text, sizeof(fps_text), "-- fps");
    }

    if (hud->has_color) {
        (void)snprintf(
            index_text,
            sizeof(index_text),
            "Indice %u  RGB %u %u %u",
            (unsigned)hud->color_index,
            (unsigned)hud->color_r,
            (unsigned)hud->color_g,
            (unsigned)hud->color_b);
    } else {
        (void)snprintf(index_text, sizeof(index_text), "Indice --");
    }

    (void)snprintf(
        line_two,
        sizeof(line_two),
        "%s   %s   %s   %s",
        zoom_text,
        render_text,
        fps_text,
        index_text);

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){0, 0, (int32_t)framebuffer->size.width, bar_height},
            7u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(framebuffer, 0, 0, (int32_t)framebuffer->size.width - 1, 0, 15u) != FRACTUS_STATUS_OK ||
        fractus_graphics_line(
            framebuffer,
            0,
            bar_height - 1,
            (int32_t)framebuffer->size.width - 1,
            bar_height - 1,
            0u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    {
        uint32_t line_scale = scale;
        int32_t line_width = 0;
        int32_t line_limit = (int32_t)framebuffer->size.width - pad * 2;

        if (fractus_font_measure_text(fonts, font, line_one, &line_width, NULL) == FRACTUS_STATUS_OK) {
            while (line_scale > 1u && line_width * (int32_t)line_scale > line_limit) {
                line_scale -= 1u;
            }
        }
        if (fractus_font_draw_text_scaled(
                framebuffer, fonts, font, pad, pad, 15u, line_one, line_scale) != FRACTUS_STATUS_OK ||
            fractus_font_draw_text_scaled(
                framebuffer, fonts, font, pad, pad + line_step, 15u, line_two, scale) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (hud->has_color) {
        swatch = text_height;
        if (swatch < (int32_t)(8u * scale)) {
            swatch = (int32_t)(8u * scale);
        }
        if (swatch + pad * 2 < (int32_t)framebuffer->size.width && swatch + pad * 2 < bar_height) {
            int32_t swatch_x = (int32_t)framebuffer->size.width - swatch - pad;
            int32_t swatch_y = (bar_height - swatch) / 2;
            fractus_color_rgba8 swatch_color = fractus_app_rgb8(hud->color_r, hud->color_g, hud->color_b);
            if (fractus_graphics_fill_rect_rgba(
                    framebuffer,
                    (fractus_rect_i32){swatch_x, swatch_y, swatch, swatch},
                    swatch_color) != FRACTUS_STATUS_OK ||
                fractus_graphics_rect(
                    framebuffer,
                    (fractus_rect_i32){swatch_x, swatch_y, swatch, swatch},
                    15u) != FRACTUS_STATUS_OK) {
                return FRACTUS_STATUS_ERROR;
            }
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_draw_render_progress(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    uint32_t percent)
{
    char text[48];
    uint32_t scale;
    int32_t text_width;
    int32_t text_height;
    int32_t pad;
    int32_t gap;
    int32_t panel_width;
    int32_t panel_height;
    int32_t panel_x;
    int32_t panel_y;
    int32_t track_width;
    int32_t track_height;
    int32_t fill_width;
    fractus_font_kind font;

    if (framebuffer == NULL || fonts == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }
    if (framebuffer->size.width < 64u || framebuffer->size.height < 48u) {
        return FRACTUS_STATUS_OK;
    }
    if (percent > 100u) {
        percent = 100u;
    }

    scale = fractus_app_drawing_text_scale(framebuffer->size.height);
    font = (framebuffer->size.width <= 1024u) ? FRACTUS_FONT_SMALL : FRACTUS_FONT_ARIAL;
    (void)snprintf(text, sizeof(text), "Calculando %u%%  ESC: parar", (unsigned)percent);
    if (fractus_font_measure_text(fonts, font, text, &text_width, &text_height) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    text_width *= (int32_t)scale;
    text_height *= (int32_t)scale;
    pad = (int32_t)(6u * scale);
    gap = (int32_t)(4u * scale);
    track_height = (int32_t)(6u * scale);
    if (track_height < 4) {
        track_height = 4;
    }
    panel_width = text_width + pad * 2;
    if (panel_width < (int32_t)(120u * scale)) {
        panel_width = (int32_t)(120u * scale);
    }
    if (panel_width > (int32_t)framebuffer->size.width - pad * 2) {
        panel_width = (int32_t)framebuffer->size.width - pad * 2;
    }
    if (panel_width < 16) {
        return FRACTUS_STATUS_OK;
    }
    panel_height = pad + text_height + gap + track_height + pad;
    if (panel_height >= (int32_t)framebuffer->size.height) {
        return FRACTUS_STATUS_OK;
    }

    panel_x = ((int32_t)framebuffer->size.width - panel_width) / 2;
    panel_y = (int32_t)framebuffer->size.height - panel_height - pad;
    if (panel_y < 0) {
        panel_y = 0;
    }
    track_width = panel_width - pad * 2;
    fill_width = (int32_t)(((int64_t)track_width * (int64_t)percent) / 100);
    if (fill_width < 0) {
        fill_width = 0;
    }
    if (fill_width > track_width) {
        fill_width = track_width;
    }

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){panel_x, panel_y, panel_width, panel_height},
            7u) != FRACTUS_STATUS_OK ||
        fractus_graphics_rect(
            framebuffer,
            (fractus_rect_i32){panel_x, panel_y, panel_width, panel_height},
            15u) != FRACTUS_STATUS_OK ||
        fractus_font_draw_text_scaled(
            framebuffer,
            fonts,
            font,
            panel_x + pad,
            panel_y + pad,
            15u,
            text,
            scale) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){panel_x + pad, panel_y + pad + text_height + gap, track_width, track_height},
            0u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fill_width > 0 &&
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){panel_x + pad, panel_y + pad + text_height + gap, fill_width, track_height},
            15u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

static int32_t fractus_app_drawing_footer_height(int32_t text_height, uint32_t scale, int line_count)
{
    int32_t scaled_text;
    int32_t gap;
    int32_t height;

    if (text_height <= 0) {
        text_height = 14;
    }
    if (line_count < 1) {
        line_count = 1;
    }

    scaled_text = text_height * (int32_t)scale;
    gap = (int32_t)(4u * scale);
    height = scaled_text * line_count + gap * (line_count - 1) + (int32_t)(12u * scale);
    if (height < 24) {
        height = 24;
    }

    return height;
}

fractus_status fractus_app_draw_drawing_footer(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *text)
{
    uint32_t scale;
    int32_t text_height;
    int32_t footer_height;
    int32_t footer_y;
    int32_t text_y;
    int32_t line_width[2];
    int32_t scaled_text;
    int32_t gap;
    int32_t block_height;
    int line_count;
    int line;
    char lines[2][256];
    const char *split;

    if (framebuffer == NULL || fonts == NULL || text == NULL || framebuffer->size.height < 24u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    split = strchr(text, '\n');
    if (split != NULL) {
        size_t length = (size_t)(split - text);

        if (length >= sizeof(lines[0])) {
            length = sizeof(lines[0]) - 1u;
        }
        memcpy(lines[0], text, length);
        lines[0][length] = '\0';
        snprintf(lines[1], sizeof(lines[1]), "%s", split + 1);
        line_count = 2;
    } else {
        snprintf(lines[0], sizeof(lines[0]), "%s", text);
        lines[1][0] = '\0';
        line_count = 1;
    }

    text_height = 0;
    line_width[0] = 0;
    line_width[1] = 0;
    if (fractus_font_measure_text(fonts, FRACTUS_FONT_ARIAL, lines[0], &line_width[0], &text_height) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    if (line_count == 2) {
        int32_t second_height = 0;

        if (fractus_font_measure_text(fonts, FRACTUS_FONT_ARIAL, lines[1], &line_width[1], &second_height) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        if (second_height > text_height) {
            text_height = second_height;
        }
    }

    scale = fractus_app_drawing_text_scale(framebuffer->size.height);
    footer_height = fractus_app_drawing_footer_height(text_height, scale, line_count);
    if ((uint32_t)footer_height > framebuffer->size.height) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    scaled_text = text_height * (int32_t)scale;
    gap = (int32_t)(4u * scale);
    block_height = scaled_text * line_count + gap * (line_count - 1);
    footer_y = (int32_t)framebuffer->size.height - footer_height;
    text_y = footer_y + (footer_height - block_height) / 2;
    if (text_y < footer_y) {
        text_y = footer_y;
    }

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){0, footer_y, (int32_t)framebuffer->size.width, footer_height},
            7u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    for (line = 0; line < line_count; ++line) {
        int32_t text_x = ((int32_t)framebuffer->size.width - line_width[line] * (int32_t)scale) / 2;

        if (text_x < 0) {
            text_x = 0;
        }
        if (fractus_font_draw_text_scaled(
                framebuffer,
                fonts,
                FRACTUS_FONT_ARIAL,
                text_x,
                text_y + line * (scaled_text + gap),
                15u,
                lines[line],
                scale) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_draw_drawing_footer_ex(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *default_text,
    const char *saved_filename,
    int allow_selection)
{
    char footer_buf[256];
    const char *text = default_text;

    if (saved_filename != NULL && saved_filename[0] != '\0') {
        if (allow_selection) {
            (void)snprintf(footer_buf, sizeof(footer_buf), "Grabado %s - ESC: menú - G: grabar - S: sel. zona - derecho: desplazar\nrueda: zoom - Z/X: avanzar/retroceder nivel zoom - M: metadatos - F/Del: flujo paleta - +/-: velocidad flujo - I: información", saved_filename);
        } else {
            (void)snprintf(footer_buf, sizeof(footer_buf), "Grabado %s - ESC o botón derecho: menú - G: grabar - M: metadatos\nF/Del: flujo paleta - +/-: velocidad flujo - I: información", saved_filename);
        }
        text = footer_buf;
    }

    return fractus_app_draw_drawing_footer(framebuffer, fonts, text);
}

fractus_status fractus_app_draw_save_feedback(
    fractus_framebuffer *framebuffer,
    uint32_t frame)
{
    int32_t h;
    int32_t w;
    const int32_t total_frames = 8;
    int32_t step;
    int32_t y0, y1;

    if (framebuffer == NULL || !framebuffer->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    h = (int32_t)framebuffer->size.height;
    w = (int32_t)framebuffer->size.width;

    if (frame > (uint32_t)total_frames) {
        frame = (uint32_t)total_frames;
    }

    step = total_frames - (int32_t)frame;
    y0 = (step * h) / total_frames;
    y1 = ((step + 1) * h) / total_frames;

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK ||
        fractus_graphics_fill_rect(
            framebuffer,
            (fractus_rect_i32){0, y0, w, y1 - y0},
            15u) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_draw_graphic_metadata_panel(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const fractus_graphic_metadata *metadata,
    int above_footer)
{
    char title[128];
    static const char rotation_format[] = "Rotación: X=%.1f Y=%.1f Z=%.1f";
    char lines[10][128];
    size_t line_count = 0u;
    int32_t max_text_width = 0;
    int32_t title_width = 0;
    int32_t text_height = 0;
    int32_t panel_width;
    int32_t panel_height;
    int32_t panel_x;
    int32_t panel_y;
    int32_t line_y;
    size_t i;

    if (framebuffer == NULL || fonts == NULL || metadata == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    title[0] = '\0';
    switch (metadata->kind) {
    case FRACTUS_GRAPHIC_KIND_MANDELBROT:
        (void)snprintf(title, sizeof(title), "Conjunto de Mandelbrot");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.mandelbrot.xmin, metadata->params.mandelbrot.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.mandelbrot.ymin, metadata->params.mandelbrot.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u", (unsigned)metadata->params.mandelbrot.max_iterations);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Radio escape: %.4g", metadata->params.mandelbrot.escape_radius_squared);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Modo color: %s",
            (metadata->params.mandelbrot.color_mode == FRACTUS_MANDELBROT_COLOR_SMOOTH) ? "Suave" : "Escape");
        break;

    case FRACTUS_GRAPHIC_KIND_MANDELBROT_DEM:
        (void)snprintf(title, sizeof(title), "Mandelbrot (DEM)");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.mandelbrot_dem.xmin, metadata->params.mandelbrot_dem.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.mandelbrot_dem.ymin, metadata->params.mandelbrot_dem.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u", (unsigned)metadata->params.mandelbrot_dem.max_iterations);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Radio escape: %.4g", metadata->params.mandelbrot_dem.escape_radius_squared);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Modo color: %s",
            (metadata->params.mandelbrot_dem.color_mode == FRACTUS_MANDELBROT_DEM_COLOR_GRADIENT) ? "Gradiente" : "Frontera");
        break;

    case FRACTUS_GRAPHIC_KIND_JULIA:
        (void)snprintf(title, sizeof(title), "Conjunto de Gaston Julia");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.julia.xmin, metadata->params.julia.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.julia.ymin, metadata->params.julia.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "C: %.6g %c %.6g i",
            metadata->params.julia.constant_real,
            (metadata->params.julia.constant_imag >= 0.0) ? '+' : '-',
            fabs(metadata->params.julia.constant_imag));
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u", (unsigned)metadata->params.julia.max_iterations);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Radio escape: %.4g", metadata->params.julia.escape_radius_squared);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Modo color: %s",
            (metadata->params.julia.color_mode == FRACTUS_JULIA_COLOR_SMOOTH) ? "Suave" : "Escape");
        break;

    case FRACTUS_GRAPHIC_KIND_JULIA_DEM:
        (void)snprintf(title, sizeof(title), "Julia (DEM)");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.julia_dem.xmin, metadata->params.julia_dem.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.julia_dem.ymin, metadata->params.julia_dem.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "C: %.6g %c %.6g i",
            metadata->params.julia_dem.constant_real,
            (metadata->params.julia_dem.constant_imag >= 0.0) ? '+' : '-',
            fabs(metadata->params.julia_dem.constant_imag));
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u", (unsigned)metadata->params.julia_dem.max_iterations);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Radio escape: %.4g", metadata->params.julia_dem.escape_radius_squared);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Modo color: %s",
            (metadata->params.julia_dem.color_mode == FRACTUS_JULIA_DEM_COLOR_GRADIENT) ? "Gradiente" : "Frontera");
        break;

    case FRACTUS_GRAPHIC_KIND_BIOMORPH:
        (void)snprintf(title, sizeof(title), "Biomorfo de Pickover");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: [%.7g, %.7g]", metadata->params.biomorph.xmin, metadata->params.biomorph.xmax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: [%.7g, %.7g]", metadata->params.biomorph.ymin, metadata->params.biomorph.ymax);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "C: %.6g %c %.6g i",
            metadata->params.biomorph.constant_real,
            (metadata->params.biomorph.constant_imag >= 0.0) ? '+' : '-',
            fabs(metadata->params.biomorph.constant_imag));
        {
            const char *eq_name = "z^2+c";
            const char *trap_name = "Re OR Im";
            switch (metadata->params.biomorph.equation) {
            case FRACTUS_BIOMORPH_EQ_Z2: eq_name = "z^2+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z3: eq_name = "z^3+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z4: eq_name = "z^4+c"; break;
            case FRACTUS_BIOMORPH_EQ_Z5: eq_name = "z^5+c"; break;
            case FRACTUS_BIOMORPH_EQ_SIN_Z: eq_name = "sin(z)+c"; break;
            case FRACTUS_BIOMORPH_EQ_EXP_Z: eq_name = "exp(z)+c"; break;
            }
            switch (metadata->params.biomorph.trap_mode) {
            case FRACTUS_BIOMORPH_TRAP_RE_OR_IM: trap_name = "Re OR Im"; break;
            case FRACTUS_BIOMORPH_TRAP_RE_AND_IM: trap_name = "Re AND Im"; break;
            case FRACTUS_BIOMORPH_TRAP_SOLO_RE: trap_name = "Solo Re"; break;
            case FRACTUS_BIOMORPH_TRAP_SOLO_IM: trap_name = "Solo Im"; break;
            }
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Ecuacion: %s | Modo: %s", eq_name, trap_name);
        }
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Iteraciones max.: %u | Cutoff: %.4g",
            (unsigned)metadata->params.biomorph.max_iterations, metadata->params.biomorph.cutoff);
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_RECTANGULAR:
        (void)snprintf(title, sizeof(title), "Punto medio");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Semilla: %u", (unsigned)metadata->params.plasma_rectangular.seed);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Dispersion: %d", (int)metadata->params.plasma_rectangular.dispersion);
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_FRACTINT:
        (void)snprintf(title, sizeof(title), "Brent Mulvey");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Semilla: %u", (unsigned)metadata->params.plasma_fractint.seed);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Grano: %d", (int)metadata->params.plasma_fractint.dispersion);
        break;

    case FRACTUS_GRAPHIC_KIND_PLASMA_CIRCULAR:
        (void)snprintf(title, sizeof(title), "Senoidal");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Semilla: %u", (unsigned)metadata->params.plasma_circular.seed);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Circulos: %d | Radio max: %d",
            (int)metadata->params.plasma_circular.circle_count, (int)metadata->params.plasma_circular.max_radius);
        break;

    case FRACTUS_GRAPHIC_KIND_NEWTON: {
        const fractus_newton_params *p = &metadata->params.newton;
        snprintf(title,sizeof title,"Fractales de Newton-Raphson");
        if (!fractus_newton_valid(p)) break;
        if (fractus_newton_has_exponent(p->model))
            snprintf(lines[line_count++],sizeof lines[0],p->model == NEWTON_POWER ?
                "%ux%u | z^%d - 1 = 0" : "%ux%u | z^%d sin(z) - 1 = 0",metadata->width,metadata->height,p->degree);
        else snprintf(lines[line_count++],sizeof lines[0],"%ux%u | %s = 0",metadata->width,metadata->height,fractus_newton_equations[p->model]);
        snprintf(lines[line_count++],sizeof lines[0],"a = %.3f %+.3fi",p->a_real,p->a_imag);
        snprintf(lines[line_count++],sizeof lines[0],"%s",fractus_newton_modes[p->mode]);
        if (p->mode == NEWTON_ESCAPE)
            snprintf(lines[line_count++],sizeof lines[0],"Iteraciones: %d | Radio de escape: %.3f",p->iterations,p->escape_radius);
        else if (p->mode <= NEWTON_ITERATIONS)
            snprintf(lines[line_count++],sizeof lines[0],"Iteraciones: %d | Tolerancia: 10^(-%d)",p->iterations,p->precision);
        else snprintf(lines[line_count++],sizeof lines[0],"Iteraciones: %d",p->iterations);
        snprintf(lines[line_count++],sizeof lines[0],"X: %.15g ... %.15g",p->window.xmin,p->window.xmax);
        snprintf(lines[line_count++],sizeof lines[0],"Y: %.15g ... %.15g",p->window.ymin,p->window.ymax);
        break;
    }
    case FRACTUS_GRAPHIC_KIND_FERN: {
        const fractus_fern_params *p = &metadata->params.fern;
        snprintf(title,sizeof title,"Helechos de Barnsley y Nicholls");
        if (!fractus_fern_valid(p)) break;
        snprintf(lines[line_count++],sizeof lines[0],"%ux%u | %s",metadata->width,metadata->height,fractus_fern_names[p->model]);
        snprintf(lines[line_count++],sizeof lines[0],"%s",fractus_fern_credit(p->model));
        snprintf(lines[line_count++],sizeof lines[0],"Puntos: %llu | Semilla: %d",(unsigned long long)fractus_fern_points(p->exponent),p->seed);
        snprintf(lines[line_count++],sizeof lines[0],"Curvatura: %d | Anchura: %d %% | Ángulo inicial: %d",p->bend,p->width_percent,p->angle);
        snprintf(lines[line_count++],sizeof lines[0],"Coloración: %s",fractus_fern_palettes[p->palette]);
        if (p->window.enabled) {
            snprintf(lines[line_count++],sizeof lines[0],"X: %.15g ... %.15g",p->window.xmin,p->window.xmax);
            snprintf(lines[line_count++],sizeof lines[0],"Y: %.15g ... %.15g",p->window.ymin,p->window.ymax);
        }
        break;
    }
    case FRACTUS_GRAPHIC_KIND_HONDA: {
        const fractus_honda_params *p = &metadata->params.honda;
        int spatial = p->model >= HONDA_MONOPODIAL;
        const char *axes = fractus_projection_axes(p->projection);
        snprintf(title,sizeof title,"Árboles y arbustos de Hisao Honda");
        snprintf(lines[line_count++],sizeof lines[0],"%ux%u | %s",metadata->width,metadata->height,
            (unsigned)p->model < HONDA_COUNT ? fractus_honda_names[p->model] : "");
        snprintf(lines[line_count++],sizeof lines[0],"Nivel: %d | Grosor: %d | Paleta: %s",
            p->level,p->width,fractus_honda_palette_name(p->palette));
        snprintf(lines[line_count++],sizeof lines[0],"Longitudes relativas: %.2f y %.2f",p->ratio[0],p->ratio[1]);
        snprintf(lines[line_count++],sizeof lines[0],"Ángulos: %.1f y %.1f | D de similitud: %.3f",
            p->angle[0],p->angle[1],fractus_honda_dimension(p));
        snprintf(lines[line_count++],sizeof lines[0],"Ramificación: %d %% | Terminación: %d %%",p->branching,p->termination);
        snprintf(lines[line_count++],sizeof lines[0],"Variación: %d %% | Semilla: %d",p->variation,p->seed);
        snprintf(lines[line_count++],sizeof lines[0],"%s | Crecimiento: %.1f %%",
            fractus_honda_leaf_name(p->leaves),100*p->growth);
        if (spatial) {
            snprintf(lines[line_count++],sizeof lines[0],"Divergencia: %.1f | X=%.1f Y=%.1f Z=%.1f",
                p->divergence,p->rotation[0],p->rotation[1],p->rotation[2]);
        }
        if (p->window.enabled) {
            snprintf(lines[line_count++],sizeof lines[0],"%c: %.15g ... %.15g",axes[0],p->window.xmin,p->window.xmax);
            snprintf(lines[line_count++],sizeof lines[0],"%c: %.15g ... %.15g",axes[1],p->window.ymin,p->window.ymax);
        }
        break;
    }
    case FRACTUS_GRAPHIC_KIND_MOUNTAINS: {
        const fractus_mountain_params *p = &metadata->params.mountains;
        const char *modes[] = {"Mapa de alturas","Malla","Superficie","Superficie iluminada"};
        snprintf(title,sizeof title,"Montañas fractales de Fournier, Fussell y Carpenter");
        snprintf(lines[line_count++],sizeof lines[0],"Resolución: %ux%u | %s",metadata->width,metadata->height,
            (unsigned)p->mode < 4 ? modes[p->mode] : "");
        snprintf(lines[line_count++],sizeof lines[0],"Semilla: %d | Nivel: %d | Rugosidad: %.1f",p->seed,p->level,p->roughness);
        snprintf(lines[line_count++],sizeof lines[0],"Altura: %.1f | Mar: %d%% | Nieve: %d%%",p->height,p->sea,p->snow);
        snprintf(lines[line_count++],sizeof lines[0],"Paleta: %s",p->natural ? "Natural" : "Fractus");
        if (p->mode != FRACTUS_TERRAIN_MAP)
            snprintf(lines[line_count++],sizeof lines[0],rotation_format,p->angles[0],p->angles[1],p->angles[2]);
        if (p->window.enabled) {
            const char *axes = p->mode == FRACTUS_TERRAIN_MAP ? "XY" : fractus_projection_axes(p->projection);
            snprintf(lines[line_count++],sizeof lines[0],"%c: %.15g ... %.15g",axes[0],p->window.xmin,p->window.xmax);
            snprintf(lines[line_count++],sizeof lines[0],"%c: %.15g ... %.15g",axes[1],p->window.ymin,p->window.ymax);
        }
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
    case FRACTUS_GRAPHIC_KIND_KOCH: {
        const fractus_curve_params *p = &metadata->params.curve;
        (void)snprintf(title, sizeof(title), "%s", metadata->kind == FRACTUS_GRAPHIC_KIND_KOCH ?
            "Copo de nieve de Helge von Koch" : metadata->kind == FRACTUS_GRAPHIC_KIND_HILBERT_3D ?
            "Curva de David Hilbert en 3D" : metadata->kind == FRACTUS_GRAPHIC_KIND_LEVY_C ?
            "Curva C de Paul Lévy" : metadata->kind == FRACTUS_GRAPHIC_KIND_GOSPER ?
            "Curva de Ralph William Gosper" : metadata->kind == FRACTUS_GRAPHIC_KIND_HILBERT_2D ?
            "Curva de David Hilbert en 2D" : metadata->kind == FRACTUS_GRAPHIC_KIND_PEANO ?
            "Curva de Giuseppe Peano" : metadata->kind == FRACTUS_GRAPHIC_KIND_HEIGHWAY_DRAGON ?
            "Dragón de John Heighway" : metadata->kind == FRACTUS_GRAPHIC_KIND_SIERPINSKI_CARPET ?
            "Alfombra de Waclaw Sierpinski" : "Triángulo de Waclaw Sierpinski");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolución: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Nivel: %d | Grosor: %d px", (int)p->level, (int)p->width);
        const char *axes = fractus_projection_axes(p->projection);
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_HILBERT_3D) {
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Proyección: %c-%c", axes[0], axes[1]);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), rotation_format,
                p->angles[0], p->angles[1], p->angles[2]);
        }
        if (p->window.enabled) {
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "%c: %.15g ... %.15g", axes[0], p->window.xmin, p->window.xmax);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "%c: %.15g ... %.15g", axes[1], p->window.ymin, p->window.ymax);
        }
        break;
    }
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
        (void)snprintf(title, sizeof(title), "Atractor de %s", metadata->kind == FRACTUS_GRAPHIC_KIND_TINKERBELL ? "Tinkerbell" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_LOZI ? "René Lozi" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_DUFFING ? "Georg Duffing" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_FIELD_GOLUBITSKY ? "Michael Field y Martin Golubitsky" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_SVENSSON ? "Johnny Svensson" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_PICKOVER ? "Clifford A. Pickover" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_PETER_DE_JONG ? "Peter de Jong" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_GUMOWSKI_MIRA ? "Igor Gumowski y Christian Mira" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_IKEDA ? "Kensuke Ikeda" : "Michel Hénon");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_DUFFING) {
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "%s | Fase: %.3f grados",
                metadata->params.map.continuous ? "Espacio de fases continuo" : "Sección de Poincaré",
                metadata->params.map.phase_deg);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Amortiguación: %.4g | Amplitud: %.4g",
                metadata->params.map.a, metadata->params.map.b);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Frec. angular: %.4g | Término lineal: %.4g",
                metadata->params.map.c, metadata->params.map.d);
        } else if (metadata->kind == FRACTUS_GRAPHIC_KIND_FIELD_GOLUBITSKY) {
            const fractus_attractor_2d_params *p = &metadata->params.map;
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Lambda: %.6g | Alfa: %.6g | Beta: %.6g", p->a, p->b, p->c);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Gamma: %.6g | Omega: %.6g | Orden: %d", p->d, p->omega, (int)p->symmetry);
        } else if (fractus_map_has_at_least_four_coefficients(metadata->params.map.kind))
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "a: %.6g | b: %.6g | c: %.6g | d: %.6g",
                metadata->params.map.a, metadata->params.map.b, metadata->params.map.c, metadata->params.map.d);
        else if (metadata->kind == FRACTUS_GRAPHIC_KIND_GUMOWSKI_MIRA)
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "a: %.4g | b: %.4g | mu: %.4g",
                metadata->params.map.a, metadata->params.map.b, metadata->params.map.mu);
        else (void)snprintf(lines[line_count++], sizeof(lines[0]), metadata->kind == FRACTUS_GRAPHIC_KIND_IKEDA ? "u: %.6g | Fase: %.6g" : "a: %.6g | b: %.6g", metadata->params.map.a, metadata->params.map.b);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Inicio: (%.6g, %.6g)", metadata->params.map.x0, metadata->params.map.y0);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Descarte: %u | Puntos: %llu",
            (unsigned)metadata->params.map.burn_in, (unsigned long long)metadata->params.map.iterations);
        if (metadata->params.map.window.enabled) {
            const fractus_attractor_window *window = &metadata->params.map.window;
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "X: %.15g ... %.15g", window->xmin, window->xmax);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Y: %.15g ... %.15g", window->ymin, window->ymax);
        }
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
        (void)snprintf(title, sizeof(title), "Atractor de %s (3D)",
            metadata->kind == FRACTUS_GRAPHIC_KIND_DUFFING_3D ? "Georg Duffing" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_CHUA ? "Leon O. Chua" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_SPROTT_F ? "Julien C. Sprott (Caso F)" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_HALVORSEN ? "Arne Dehli Halvorsen" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_THOMAS ? "René Thomas" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_AIZAWA ? "Yoji Aizawa" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_DADRAS ? "Sara Dadras" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_CHEN ? "Guanrong Chen" :
            metadata->kind == FRACTUS_GRAPHIC_KIND_ROSSLER ? "Otto E. Roessler" : "Edward N. Lorenz");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_DUFFING_3D) {
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Amortiguación: %.2f | Amplitud: %.2f",
                metadata->params.flow.sigma, metadata->params.flow.rho);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Frec. angular: %.2f | Término lineal: %.2f",
                metadata->params.flow.beta, metadata->params.flow.d);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Fase inicial: %.2f grados", metadata->params.flow.e);
        } else if (metadata->kind == FRACTUS_GRAPHIC_KIND_CHUA)
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Alfa: %.2f | Beta: %.2f",
                metadata->params.flow.sigma, metadata->params.flow.rho);
        else if (metadata->kind == FRACTUS_GRAPHIC_KIND_HALVORSEN || metadata->kind == FRACTUS_GRAPHIC_KIND_SPROTT_F)
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "a: %.2f", metadata->params.flow.sigma);
        else if (metadata->kind == FRACTUS_GRAPHIC_KIND_THOMAS)
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "b: %.6f", metadata->params.flow.rho);
        else
            (void)snprintf(lines[line_count++], sizeof(lines[0]), metadata->kind != FRACTUS_GRAPHIC_KIND_LORENZ ? "a: %.4g | b: %.4g | c: %.4g" : "Sigma: %.4g | Rho: %.4g | Beta: %.4g",
            metadata->params.flow.sigma, metadata->params.flow.rho, metadata->params.flow.beta);
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_DADRAS)
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "d: %.4g | e: %.4g",
                metadata->params.flow.d, metadata->params.flow.e);
        if (metadata->kind == FRACTUS_GRAPHIC_KIND_AIZAWA)
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "d: %.4g | e: %.4g | f: %.4g",
                metadata->params.flow.d, metadata->params.flow.e, metadata->params.flow.f);
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "dt: %.4g | Iteraciones: %u",
            metadata->params.flow.dt, (unsigned)metadata->params.flow.iterations);
        {
            const char *proj_name = "Plano X-Z";
            switch (metadata->params.flow.projection) {
            case FRACTUS_FLOW_PROJECTION_XZ: proj_name = "Plano X-Z"; break;
            case FRACTUS_FLOW_PROJECTION_XY: proj_name = "Plano X-Y"; break;
            case FRACTUS_FLOW_PROJECTION_YZ: proj_name = "Plano Y-Z"; break;
            case FRACTUS_FLOW_PROJECTION_CUSTOM: proj_name = "Vista 3D (U-V)"; break;
            }
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "Proyección: %s", proj_name);
        }
        (void)snprintf(lines[line_count++], sizeof(lines[0]), rotation_format,
            metadata->params.flow.rot_x, metadata->params.flow.rot_y, metadata->params.flow.rot_z);
        if (metadata->params.flow.window.enabled) {
            const fractus_attractor_window *window = &metadata->params.flow.window;
            const char *axes = fractus_projection_axes(metadata->params.flow.projection);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "%c: %.15g ... %.15g", axes[0], window->xmin, window->xmax);
            (void)snprintf(lines[line_count++], sizeof(lines[0]), "%c: %.15g ... %.15g", axes[1], window->ymin, window->ymax);
        }
        break;

    case FRACTUS_GRAPHIC_KIND_UNKNOWN:
    default:
        (void)snprintf(title, sizeof(title), "Dibujo Fractus-x64");
        (void)snprintf(lines[line_count++], sizeof(lines[0]), "Resolucion: %ux%u", (unsigned)metadata->width, (unsigned)metadata->height);
        break;
    }

    uint32_t scale = fractus_app_drawing_text_scale(framebuffer->size.height);
    fractus_font_kind font = (framebuffer->size.width <= 1024u) ? FRACTUS_FONT_SMALL : FRACTUS_FONT_ARIAL;
    int32_t pad_x = (int32_t)(((font == FRACTUS_FONT_ARIAL) ? 12u : 8u) * scale);
    int32_t pad_y = (int32_t)(((font == FRACTUS_FONT_ARIAL) ? 8u : 6u) * scale);
    int32_t title_margin = (int32_t)(((font == FRACTUS_FONT_ARIAL) ? 10u : 7u) * scale);
    int32_t line_gap = (int32_t)(((font == FRACTUS_FONT_ARIAL) ? 4u : 3u) * scale);
    int32_t margin = (int32_t)(8u * scale);
    int32_t line_step;
    int32_t bottom_reserve = margin;
    int32_t sep_inset = (int32_t)(6u * scale);

    if (fractus_font_measure_text(fonts, font, title, &title_width, &text_height) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    if (text_height <= 0) {
        text_height = (font == FRACTUS_FONT_ARIAL) ? 14 : 9;
    }
    title_width *= (int32_t)scale;
    text_height *= (int32_t)scale;
    max_text_width = title_width;
    for (i = 0u; i < line_count; ++i) {
        int32_t w = 0;
        int32_t h = 0;
        if (fractus_font_measure_text(fonts, font, lines[i], &w, &h) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        w *= (int32_t)scale;
        if (w > max_text_width) {
            max_text_width = w;
        }
    }

    line_step = text_height + line_gap;
    panel_width = max_text_width + pad_x * 2;
    if (panel_width < (int32_t)(220u * scale)) {
        panel_width = (int32_t)(220u * scale);
    }
    if (panel_width > (int32_t)framebuffer->size.width) {
        panel_width = (int32_t)framebuffer->size.width;
    }
    panel_height = pad_y + text_height + title_margin + (int32_t)line_count * line_step + pad_y;

    if (above_footer) {
        int32_t footer_text_height = 0;
        int32_t footer_height;
        if (fractus_font_measure_text(fonts, FRACTUS_FONT_ARIAL, "X", NULL, &footer_text_height) != FRACTUS_STATUS_OK ||
            footer_text_height <= 0) {
            footer_text_height = 14;
        }
        footer_height = fractus_app_drawing_footer_height(footer_text_height, scale, 2);
        bottom_reserve += footer_height;
    }

    panel_x = (int32_t)framebuffer->size.width - panel_width - margin;
    panel_y = (int32_t)framebuffer->size.height - panel_height - bottom_reserve;
    if (panel_x < 0) {
        panel_x = 0;
    }
    if (panel_y < 0) {
        panel_y = 0;
    }

    if (fractus_framebuffer_begin_chrome(framebuffer) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* Fondo gris oscuro (7u) con relieve biselado y texto blanco (15u) */
    (void)fractus_graphics_fill_rect(
        framebuffer,
        (fractus_rect_i32){panel_x, panel_y, panel_width, panel_height},
        7u);
    (void)fractus_graphics_rect(
        framebuffer,
        (fractus_rect_i32){panel_x, panel_y, panel_width, panel_height},
        15u);
    (void)fractus_graphics_line(framebuffer, panel_x + 1, panel_y + panel_height - 1, panel_x + panel_width - 1, panel_y + panel_height - 1, 0u);
    (void)fractus_graphics_line(framebuffer, panel_x + panel_width - 1, panel_y + 1, panel_x + panel_width - 1, panel_y + panel_height - 1, 0u);

    /* Titulo del panel */
    (void)fractus_font_draw_text_scaled(framebuffer, fonts, font, panel_x + pad_x, panel_y + pad_y, 15u, title, scale);
    {
        int32_t sep_y = panel_y + pad_y + text_height + title_margin / 2;
        (void)fractus_graphics_line(framebuffer, panel_x + sep_inset, sep_y, panel_x + panel_width - sep_inset - 1, sep_y, 8u);
        (void)fractus_graphics_line(framebuffer, panel_x + sep_inset, sep_y + 1, panel_x + panel_width - sep_inset - 1, sep_y + 1, 0u);
    }

    /* Lineas de parametros y coordenadas */
    line_y = panel_y + pad_y + text_height + title_margin;
    for (i = 0u; i < line_count; ++i) {
        (void)fractus_font_draw_text_scaled(framebuffer, fonts, font, panel_x + pad_x, line_y, 15u, lines[i], scale);
        line_y += line_step;
    }

    return FRACTUS_STATUS_OK;
}
