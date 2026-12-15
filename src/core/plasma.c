#include "core/plasma.h"

#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>

#ifdef _OPENMP
#include <omp.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* El índice 0 es la marca de «píxel sin calcular». El plasma rectangular usa 1..255. */
static void fractus_plasma_color_limits(
    const fractus_plasma_params *params,
    uint32_t *min_color,
    uint32_t *max_color)
{
    uint32_t low = params->palette_offset;
    uint32_t high = (uint32_t)params->palette_offset + (uint32_t)params->palette_span - 1u;

    if (low < 1u) {
        low = 1u;
    }
    if (high > 255u) {
        high = 255u;
    }
    if (high < low) {
        high = low;
    }

    *min_color = low;
    *max_color = high;
}

static uint8_t fractus_plasma_random_color(const fractus_plasma_params *params)
{
    uint32_t min_color;
    uint32_t max_color;

    fractus_plasma_color_limits(params, &min_color, &max_color);
    return (uint8_t)(min_color + (rand() % (max_color - min_color + 1u)));
}

static fractus_status fractus_plasma_adjust(
    fractus_framebuffer *framebuffer,
    const fractus_plasma_params *params,
    int32_t xa,
    int32_t ya,
    int32_t x,
    int32_t y,
    int32_t xb,
    int32_t yb)
{
    uint8_t current;
    uint8_t a;
    uint8_t b;
    int32_t span;
    int32_t displacement;
    int32_t value;
    uint32_t min_color;
    uint32_t max_color;

    if (fractus_framebuffer_get_pixel(framebuffer, (uint32_t)x, (uint32_t)y, &current) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (current != 0u) {
        return FRACTUS_STATUS_OK;
    }

    if (fractus_framebuffer_get_pixel(framebuffer, (uint32_t)xa, (uint32_t)ya, &a) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_get_pixel(framebuffer, (uint32_t)xb, (uint32_t)yb, &b) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    span = abs(xa - xb) + abs(ya - yb);
    displacement = (params->dispersion * ((rand() % 32768) - 16383) * span) >> 18;
    value = ((int32_t)a + (int32_t)b + 1) / 2 + displacement;
    fractus_plasma_color_limits(params, &min_color, &max_color);

    if (value < (int32_t)min_color) {
        value = (int32_t)min_color;
    }

    if (value > (int32_t)max_color) {
        value = (int32_t)max_color;
    }

    return fractus_framebuffer_set_pixel(framebuffer, (uint32_t)x, (uint32_t)y, (uint8_t)value);
}

static fractus_status fractus_plasma_divide(
    fractus_framebuffer *framebuffer,
    const fractus_plasma_params *params,
    int32_t x1,
    int32_t y1,
    int32_t x2,
    int32_t y2)
{
    int32_t x;
    int32_t y;
    uint8_t center;
    uint8_t p1;
    uint8_t p2;
    uint8_t p3;
    uint8_t p4;
    uint8_t average;
    uint32_t min_color;
    uint32_t max_color;

    if (x2 - x1 < 2 && y2 - y1 < 2) {
        return FRACTUS_STATUS_OK;
    }

    x = (x1 + x2) >> 1;
    y = (y1 + y2) >> 1;

    if (fractus_plasma_adjust(framebuffer, params, x1, y1, x, y1, x2, y1) != FRACTUS_STATUS_OK ||
        fractus_plasma_adjust(framebuffer, params, x2, y1, x2, y, x2, y2) != FRACTUS_STATUS_OK ||
        fractus_plasma_adjust(framebuffer, params, x1, y2, x, y2, x2, y2) != FRACTUS_STATUS_OK ||
        fractus_plasma_adjust(framebuffer, params, x1, y1, x1, y, x1, y2) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (fractus_framebuffer_get_pixel(framebuffer, (uint32_t)x, (uint32_t)y, &center) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (center == 0u) {
        if (fractus_framebuffer_get_pixel(framebuffer, (uint32_t)x1, (uint32_t)y1, &p1) != FRACTUS_STATUS_OK ||
            fractus_framebuffer_get_pixel(framebuffer, (uint32_t)x2, (uint32_t)y1, &p2) != FRACTUS_STATUS_OK ||
            fractus_framebuffer_get_pixel(framebuffer, (uint32_t)x2, (uint32_t)y2, &p3) != FRACTUS_STATUS_OK ||
            fractus_framebuffer_get_pixel(framebuffer, (uint32_t)x1, (uint32_t)y2, &p4) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }

        average = (uint8_t)(((uint32_t)p1 + (uint32_t)p2 + (uint32_t)p3 + (uint32_t)p4 + 2u) >> 2);
        fractus_plasma_color_limits(params, &min_color, &max_color);
        if (average < min_color) {
            average = (uint8_t)min_color;
        }
        if (average > max_color) {
            average = (uint8_t)max_color;
        }
        if (fractus_framebuffer_set_pixel(framebuffer, (uint32_t)x, (uint32_t)y, average) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (fractus_plasma_divide(framebuffer, params, x1, y1, x, y) != FRACTUS_STATUS_OK ||
        fractus_plasma_divide(framebuffer, params, x, y1, x2, y) != FRACTUS_STATUS_OK ||
        fractus_plasma_divide(framebuffer, params, x, y, x2, y2) != FRACTUS_STATUS_OK ||
        fractus_plasma_divide(framebuffer, params, x1, y, x, y2) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_fractal_render_plasma(
    fractus_framebuffer *framebuffer,
    const fractus_plasma_params *params)
{
    if (framebuffer == NULL || params == NULL || !framebuffer->initialized ||
        params->palette_span == 0u || params->dispersion <= 0) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    srand(params->seed);

    if (fractus_framebuffer_clear(framebuffer, 0u) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_set_pixel(framebuffer, 0u, 0u, fractus_plasma_random_color(params)) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_set_pixel(framebuffer, framebuffer->size.width - 1u, 0u, fractus_plasma_random_color(params)) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_set_pixel(framebuffer, framebuffer->size.width - 1u, framebuffer->size.height - 1u, fractus_plasma_random_color(params)) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_set_pixel(framebuffer, 0u, framebuffer->size.height - 1u, fractus_plasma_random_color(params)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_plasma_divide(
        framebuffer,
        params,
        0,
        0,
        (int32_t)framebuffer->size.width - 1,
        (int32_t)framebuffer->size.height - 1);
}

/* Fractint 18: la amplitud es 320 >> nivel, no el lado en píxeles.
   El centro es la media de los cuatro puntos medios ya desplazados. */
static uint8_t fractus_plasma_fractint_corner(const fractus_plasma_params *params)
{
    uint32_t min_color;
    uint32_t max_color;
    uint32_t pcolors;
    uint32_t value;

    fractus_plasma_color_limits(params, &min_color, &max_color);
    pcolors = max_color - min_color + 1u;
    if (pcolors < 2u) {
        return (uint8_t)min_color;
    }

    value = (((uint32_t)(rand() % 32768) / pcolors) * (pcolors - 1u)) >> 7;
    if (value >= pcolors) {
        value = pcolors - 1u;
    }

    return (uint8_t)(min_color + value);
}

static fractus_status fractus_plasma_fractint_adjust(
    fractus_framebuffer *framebuffer,
    const fractus_plasma_params *params,
    int32_t iparmx,
    int32_t recur1,
    int32_t xa,
    int32_t ya,
    int32_t x,
    int32_t y,
    int32_t xb,
    int32_t yb,
    uint8_t *written)
{
    uint8_t current;
    uint8_t a;
    uint8_t b;
    int32_t displacement;
    int32_t value;
    uint32_t min_color;
    uint32_t max_color;

    if (fractus_framebuffer_get_pixel(framebuffer, (uint32_t)x, (uint32_t)y, &current) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (current != 0u) {
        *written = current;
        return FRACTUS_STATUS_OK;
    }

    if (fractus_framebuffer_get_pixel(framebuffer, (uint32_t)xa, (uint32_t)ya, &a) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_get_pixel(framebuffer, (uint32_t)xb, (uint32_t)yb, &b) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    displacement = (iparmx * ((rand() % 32768) - 16383) * recur1) >> 18;
    value = (((int32_t)a + (int32_t)b + 1) >> 1) + displacement;
    fractus_plasma_color_limits(params, &min_color, &max_color);

    if (value < (int32_t)min_color) {
        value = (int32_t)min_color;
    }
    if (value > (int32_t)max_color) {
        value = (int32_t)max_color;
    }

    *written = (uint8_t)value;
    return fractus_framebuffer_set_pixel(framebuffer, (uint32_t)x, (uint32_t)y, *written);
}

static fractus_status fractus_plasma_fractint_divide(
    fractus_framebuffer *framebuffer,
    const fractus_plasma_params *params,
    int32_t iparmx,
    int32_t x1,
    int32_t y1,
    int32_t x2,
    int32_t y2,
    int32_t recur_level)
{
    int32_t x;
    int32_t y;
    int32_t recur1;
    uint8_t edge;
    uint32_t sum;
    uint8_t center;
    uint32_t average;
    uint32_t min_color;
    uint32_t max_color;

    if (x2 - x1 < 2 && y2 - y1 < 2) {
        return FRACTUS_STATUS_OK;
    }

    ++recur_level;
    recur1 = (recur_level >= 16) ? 0 : (320 >> recur_level);
    x = (x1 + x2) >> 1;
    y = (y1 + y2) >> 1;

    if (fractus_plasma_fractint_adjust(framebuffer, params, iparmx, recur1, x1, y1, x, y1, x2, y1, &edge) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    sum = edge;
    if (fractus_plasma_fractint_adjust(framebuffer, params, iparmx, recur1, x2, y1, x2, y, x2, y2, &edge) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    sum += edge;
    if (fractus_plasma_fractint_adjust(framebuffer, params, iparmx, recur1, x1, y2, x, y2, x2, y2, &edge) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    sum += edge;
    if (fractus_plasma_fractint_adjust(framebuffer, params, iparmx, recur1, x1, y1, x1, y, x1, y2, &edge) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    sum += edge;

    if (fractus_framebuffer_get_pixel(framebuffer, (uint32_t)x, (uint32_t)y, &center) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (center == 0u) {
        average = (sum + 2u) >> 2;
        fractus_plasma_color_limits(params, &min_color, &max_color);
        if (average < min_color) {
            average = min_color;
        }
        if (average > max_color) {
            average = max_color;
        }
        if (fractus_framebuffer_set_pixel(framebuffer, (uint32_t)x, (uint32_t)y, (uint8_t)average) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (fractus_plasma_fractint_divide(framebuffer, params, iparmx, x1, y1, x, y, recur_level) != FRACTUS_STATUS_OK ||
        fractus_plasma_fractint_divide(framebuffer, params, iparmx, x, y1, x2, y, recur_level) != FRACTUS_STATUS_OK ||
        fractus_plasma_fractint_divide(framebuffer, params, iparmx, x, y, x2, y2, recur_level) != FRACTUS_STATUS_OK ||
        fractus_plasma_fractint_divide(framebuffer, params, iparmx, x1, y, x, y2, recur_level) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_fractal_render_plasma_fractint(
    fractus_framebuffer *framebuffer,
    const fractus_plasma_params *params)
{
    int32_t iparmx;

    if (framebuffer == NULL || params == NULL || !framebuffer->initialized ||
        params->palette_span == 0u || params->dispersion <= 0) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    iparmx = params->dispersion * 8;
    if (iparmx > 800) {
        iparmx = 800;
    }

    srand(params->seed);

    if (fractus_framebuffer_clear(framebuffer, 0u) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_set_pixel(framebuffer, 0u, 0u, fractus_plasma_fractint_corner(params)) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_set_pixel(framebuffer, framebuffer->size.width - 1u, 0u, fractus_plasma_fractint_corner(params)) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_set_pixel(framebuffer, framebuffer->size.width - 1u, framebuffer->size.height - 1u, fractus_plasma_fractint_corner(params)) != FRACTUS_STATUS_OK ||
        fractus_framebuffer_set_pixel(framebuffer, 0u, framebuffer->size.height - 1u, fractus_plasma_fractint_corner(params)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    return fractus_plasma_fractint_divide(
        framebuffer,
        params,
        iparmx,
        0,
        0,
        (int32_t)framebuffer->size.width - 1,
        (int32_t)framebuffer->size.height - 1,
        0);
}

static void fractus_plasma_circular_release(
    float *center_x,
    float *center_y,
    float *inv_wavelength,
    float *phase,
    float *weight,
    float *sum_buffer)
{
    free(center_x);
    free(center_y);
    free(inv_wavelength);
    free(phase);
    free(weight);
    free(sum_buffer);
}

/* libm y una región OpenMP nueva cada pocas filas costaban más que las ondas
   cuando hay pocos círculos. El polinomio cae en el mismo índice de paleta. */
static float fractus_plasma_sinf(float x)
{
    const float pi = 3.14159265358979323846f;
    const float inv_pi = 0.31830988618379067154f;
    float z;
    int n;

    z = x * inv_pi;
    n = (int)(z + (z >= 0.0f ? 0.5f : -0.5f));
    x = x - (float)n * pi;
    if ((n % 2) != 0) {
        x = -x;
    }
    z = x * x;
    return x * (1.0f + z * (-1.6666666666666666e-1f + z * (8.333333333333333e-3f + z * (-1.984126984126984e-4f + z * (2.755731922398589e-6f + z * -2.505210838544172e-8f)))));
}

static float fractus_plasma_circular_sample(
    float pixel_x,
    float pixel_y,
    const float *center_x,
    const float *center_y,
    const float *inv_wavelength,
    const float *phase,
    const float *weight,
    int32_t circle_count)
{
    float sum = 0.0f;
    int32_t n;

    for (n = 0; n < circle_count; ++n) {
        float dx = pixel_x - center_x[n];
        float dy = pixel_y - center_y[n];
        sum += weight[n] * fractus_plasma_sinf(sqrtf(dx * dx + dy * dy) * inv_wavelength[n] + phase[n]);
    }
    return sum;
}

fractus_status fractus_fractal_render_plasma_circular_with_progress(
    fractus_framebuffer *framebuffer,
    const fractus_plasma_circular_params *params,
    const fractus_render_progress *progress)
{
    int32_t y;
    int32_t n;
    float *center_x;
    float *center_y;
    float *inv_wavelength;
    float *phase;
    float *weight;
    float *sum_buffer;
    float base_radius;
    float s_min = 1.0e30f;
    float s_max = -1.0e30f;
    float range;
    size_t total_pixels;
    int report_tick = 0;
    uint32_t last_report = 0u;
    atomic_uint rows_done;
    atomic_int stop;

    if (framebuffer == NULL || params == NULL || !framebuffer->initialized ||
        params->palette_span == 0u || params->circle_count <= 0 || params->max_radius <= 0) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    atomic_init(&rows_done, 0u);
    atomic_init(&stop, 0);

    total_pixels = (size_t)framebuffer->size.width * (size_t)framebuffer->size.height;
    center_x = (float *)malloc((size_t)params->circle_count * sizeof(*center_x));
    center_y = (float *)malloc((size_t)params->circle_count * sizeof(*center_y));
    inv_wavelength = (float *)malloc((size_t)params->circle_count * sizeof(*inv_wavelength));
    phase = (float *)malloc((size_t)params->circle_count * sizeof(*phase));
    weight = (float *)malloc((size_t)params->circle_count * sizeof(*weight));
    sum_buffer = (float *)malloc(total_pixels * sizeof(*sum_buffer));

    if (center_x == NULL || center_y == NULL || inv_wavelength == NULL || phase == NULL || weight == NULL || sum_buffer == NULL) {
        fractus_plasma_circular_release(center_x, center_y, inv_wavelength, phase, weight, sum_buffer);
        return FRACTUS_STATUS_ERROR;
    }

    srand(params->seed);
    base_radius = (float)params->max_radius;
    if (base_radius < 2.0f) {
        base_radius = 2.0f;
    }

    for (n = 0; n < params->circle_count; ++n) {
        double radius_factor;
        double wavelength;

        center_x[n] = (float)(((double)rand() / (double)RAND_MAX) * (double)framebuffer->size.width);
        center_y[n] = (float)(((double)rand() / (double)RAND_MAX) * (double)framebuffer->size.height);

        radius_factor = 0.4 + (((double)rand() / (double)RAND_MAX) * 1.2);
        wavelength = (double)base_radius * radius_factor;
        if (wavelength < 2.0) {
            wavelength = 2.0;
        }

        inv_wavelength[n] = (float)((2.0 * M_PI) / wavelength);
        phase[n] = (float)(((double)rand() / (double)RAND_MAX) * 2.0 * M_PI);
        weight[n] = (float)(0.5 + (((double)rand() / (double)RAND_MAX) * 0.5));
    }

    #pragma omp parallel for schedule(dynamic, 8) firstprivate(report_tick) reduction(min:s_min) reduction(max:s_max)
    for (y = 0; y < (int32_t)framebuffer->size.height; ++y) {
        int32_t x;

        if (atomic_load(&stop) != 0) {
            continue;
        }
        for (x = 0; x < (int32_t)framebuffer->size.width; ++x) {
            float sum = fractus_plasma_circular_sample(
                (float)x,
                (float)y,
                center_x,
                center_y,
                inv_wavelength,
                phase,
                weight,
                params->circle_count);
            size_t idx = (size_t)y * (size_t)framebuffer->size.width + (size_t)x;

            sum_buffer[idx] = sum;
            if (sum < s_min) {
                s_min = sum;
            }
            if (sum > s_max) {
                s_max = sum;
            }
        }
        atomic_fetch_add(&rows_done, 1u);
        report_tick++;
        if (progress != NULL && progress->report != NULL &&
#ifdef _OPENMP
            omp_get_thread_num() == 0 &&
#endif
            (report_tick & 7) == 0) {
            last_report = atomic_load(&rows_done);
            if (fractus_render_progress_report(progress, last_report, framebuffer->size.height) != 0) {
                atomic_store(&stop, 1);
            }
        }
    }

    /* The primary thread may receive fewer than eight rows. Report completion
       on the calling thread before committing any pixels. */
    if (atomic_load(&stop) != 0 ||
        (last_report < framebuffer->size.height &&
         fractus_render_progress_report(progress, framebuffer->size.height, framebuffer->size.height) != 0)) {
        fractus_plasma_circular_release(center_x, center_y, inv_wavelength, phase, weight, sum_buffer);
        return FRACTUS_STATUS_CANCELLED;
    }

    range = s_max - s_min;
    if (range <= 0.0f) {
        range = 1.0f;
    }

    #pragma omp parallel for schedule(dynamic, 8)
    for (y = 0; y < (int32_t)framebuffer->size.height; ++y) {
        int32_t x;

        for (x = 0; x < (int32_t)framebuffer->size.width; ++x) {
            size_t idx = (size_t)y * (size_t)framebuffer->size.width + (size_t)x;
            float normalized = (sum_buffer[idx] - s_min) / range;
            uint8_t color_index;

            if (normalized < 0.0f) {
                normalized = 0.0f;
            } else if (normalized > 1.0f) {
                normalized = 1.0f;
            }

            color_index = (uint8_t)(params->palette_offset + (uint32_t)(normalized * (float)(params->palette_span - 1u)));
            framebuffer->index_pixels[(size_t)y * framebuffer->pitch_pixels + (size_t)x] = color_index;
        }
    }

    fractus_plasma_circular_release(center_x, center_y, inv_wavelength, phase, weight, sum_buffer);

    framebuffer->pixels_dirty = 1;
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_fractal_render_plasma_circular(
    fractus_framebuffer *framebuffer,
    const fractus_plasma_circular_params *params)
{
    return fractus_fractal_render_plasma_circular_with_progress(framebuffer, params, NULL);
}
