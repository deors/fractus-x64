#include "app/animation_config.h"
#include "app/julia_playback.h"
#include "app/display.h"
#include <stdio.h>

#include <math.h>

enum {
    X = 135
};

enum {
    LINEAR, CIRCULAR, ELLIPTICAL, PREVIOUS, SAVE, NEXT, CANCEL,
    STEPPERS
};

typedef struct playback_choice {
    const char *label;
    const char *alternatives[2];
    uint8_t *value;
    uint8_t left_value;
} playback_choice;

static const char *const labels[] = {
    "Inicio real", "Inicio imaginario", "Final real", "Final imaginario",
    "Centro real", "Centro imaginario", "Radio", "Radio horizontal", "Radio vertical"
};

/* The last numeric row always edits the duration. */
static int value_index(uint8_t path, int row)
{
    if (path == FRACTUS_JULIA_LINEAR) {
        return FRACTUS_START_REAL + row;
    }
    if (row < 2) {
        return FRACTUS_CENTER_REAL + row;
    }
    return path == FRACTUS_JULIA_CIRCULAR ? FRACTUS_CIRCLE_RADIUS : FRACTUS_RADIUS_X + row - 2;
}

static void store_field(fractus_julia_path path, fractus_julia_animation *a, int row, int count,
                        const fractus_ui_numeric_field *field)
{
    if (row == count) {
        int32_t seconds;
        if (fractus_ui_numeric_field_get_int(field, &seconds) == FRACTUS_STATUS_OK) {
            a->seconds = (int16_t)seconds;
        }
    } else {
        double value;
        if (fractus_ui_numeric_field_get_float(field, &value) == FRACTUS_STATUS_OK) {
            a->values[value_index(path, row)] = (int16_t)lround(value * FRACTUS_ANIMATION_SCALE);
        }
    }
}

static void step_field(fractus_julia_path path, fractus_julia_animation *a, int row, int count, int sign)
{
    if (row == count) {
        a->seconds = (int16_t)fractus_app_clamp_i32(a->seconds + sign, 1, FRACTUS_ANIMATION_MAX_SECONDS);
    } else {
        int index = value_index(path, row);
        int minimum = index >= FRACTUS_CIRCLE_RADIUS ? 1 : -FRACTUS_ANIMATION_LIMIT;
        a->values[index] = (int16_t)fractus_app_clamp_i32(a->values[index] + sign * 100,
                                                          minimum, FRACTUS_ANIMATION_LIMIT);
    }
}

static fractus_app_menu_entry button(int x, int y, int width, const char *text)
{
    return (fractus_app_menu_entry){{X + x, y, width, 21}, 8u, 0u, text};
}

fractus_status fractus_app_animation_config(fractus_app_state *state)
{
    const int selector = state->view == FRACTUS_APP_VIEW_JULIA_ANIMATION;
    static const char *const titles[] = {
        "Parámetros de conjuntos fractales (3/5)",
        "Parámetros de conjuntos fractales (4/5)",
        "Parámetros de conjuntos fractales (5/5)"
    };
    static const char *const groups[] = {
        "Animación de Julia - Lineal", "Animación de Julia - Circular", "Animación de Julia - Elíptica"
    };
    const int selected = state->animation_page != FRACTUS_JULIA_PATH_COUNT;
    const fractus_julia_path path = selected ? state->animation_page : FRACTUS_JULIA_LINEAR;
    fractus_julia_animation *a = &state->config_draft.julia_animations[path];
    fractus_ui_context *ui = &state->ui;
    fractus_framebuffer *fb = &state->core.ui_framebuffer;
    const fractus_font_library *fonts = &state->fonts;
    fractus_ui_numeric_field *fields = state->animation_fields;
    const int count = path == FRACTUS_JULIA_CIRCULAR ? 3 : 4;
    const int linear = path == FRACTUS_JULIA_LINEAR;
    const int first = selector ? 102 : 48;
    const int duration = first + 26 * (selector ? 4 : count) + 28;
    const int bottom = duration + (selector || linear ? 124 : 98);
    const int Y = (480 - (bottom + 56)) / 2;
    const int first_button = selector ? LINEAR : PREVIOUS;
    const playback_choice choices[] = {
        {"Sentido", {linear ? "Inicio a final" : "Antihorario",
                     linear ? "Final a inicio" : "Horario"}, &a->reverse, 0},
        {"Repetir", {"Sí", "No"}, &a->repeat, 1},
        {"Ida y vuelta", {"Sí", "No"}, &a->ping_pong, 1}
    };
    const int rows = selected ? (linear ? 3 : 2) : 0;
    const int buttons = selected ? STEPPERS + 2 * (count + 1) : CANCEL + 1;
    const int total = buttons + 2 * rows;
    fractus_ui_radio_option radios[2 * FRACTUS_APP_ARRAY_COUNT(choices)];
    fractus_app_menu_entry entries[STEPPERS + 10] = {0};
    fractus_ui_menu_option options[FRACTUS_APP_ARRAY_COUNT(entries) + FRACTUS_APP_ARRAY_COUNT(radios)];
    int action = -1;
    int cancelled = 0;

    if (fractus_app_render_main_menu(fb, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(fb, X, Y, X + 369, Y + bottom + 56) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(fb, fonts, FRACTUS_FONT_ARIAL, X + 185, Y + 4, 15u,
                                      selector ? "Animación de Julia" : titles[path]) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }
    if (!selector) {
        fractus_app_fill_fractals_page_buttons(&entries[PREVIOUS], X, Y + bottom + 26,
                                               1, path != FRACTUS_JULIA_ELLIPTICAL);
    } else {
        if (fractus_ui_draw_group_box(fb, fonts, X + 5, Y + 32, X + 364, Y + 78, 8u, 0u,
                                      "Animación de Julia - Trayectoria") != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        entries[LINEAR] = button(15, Y + 48, 106, "Lineal");
        entries[CIRCULAR] = button(132, Y + 48, 106, "Circular");
        entries[ELLIPTICAL] = button(249, Y + 48, 106, "Elíptica");
        entries[SAVE] = button(15, Y + bottom + 26, 106, "Animar");
        entries[CANCEL] = (fractus_app_menu_entry){{X + 249, Y + bottom + 26, 106, 21}, 0u, 15u, "Volver"};
        if (!selected) {
            entries[SAVE].text_color = 7u;
        } else {
            for (int i = LINEAR; i <= ELLIPTICAL; ++i) {
                entries[i].text_color = i == (int)path ? 0u : 7u;
            }
        }
    }

    if (selected &&
        (fractus_ui_draw_group_box(fb, fonts, X + 5, Y + first - 16, X + 364, Y + duration - 24, 8u, 0u,
                                   selector ? "Parámetros de la trayectoria" : groups[path]) != FRACTUS_STATUS_OK ||
         fractus_ui_draw_group_box(fb, fonts, X + 5, Y + duration - 16, X + 364, Y + bottom, 8u, 0u,
                                   "Reproducción") != FRACTUS_STATUS_OK ||
         fractus_ui_draw_text_centered(fb, fonts, FRACTUS_FONT_SMALL, X + 185, Y + bottom + 8, 0u,
             selector ? "Esc para cambiar de trayectoria. V durante la animación para grabar MP4." : "Guardar conserva los cambios de las cinco páginas.") != FRACTUS_STATUS_OK)) {
        return FRACTUS_STATUS_ERROR;
    }

    for (int i = 0; selected && i <= count; ++i) {
        int y = i == count ? duration : first + 26 * i;
        fractus_rect_i32 bounds = {X + 189, Y + y, 73, 20};
        const char *label = "Duración (1-600 s)";
        if (i == count) {
            if (!fields[i].editing) {
                fractus_ui_numeric_field_init_int(&fields[i], bounds, a->seconds, 1, FRACTUS_ANIMATION_MAX_SECONDS);
            }
        } else {
            int index = value_index(path, i);
            label = labels[index];
            if (!fields[i].editing) {
                double limit = (double)FRACTUS_ANIMATION_LIMIT / FRACTUS_ANIMATION_SCALE;
                double min = index >= FRACTUS_CIRCLE_RADIUS ? 1.0 / FRACTUS_ANIMATION_SCALE : -limit;
                fractus_ui_numeric_field_init_float(&fields[i], bounds,
                    (double)a->values[index] / FRACTUS_ANIMATION_SCALE, min, limit, 4);
            }
        }
        entries[STEPPERS + 2 * i] = button(269, Y + y, 41, "-");
        entries[STEPPERS + 2 * i + 1] = button(314, Y + y, 41, "+");
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, X + 15, Y + y + 5, 0u, label) != FRACTUS_STATUS_OK ||
            fractus_ui_draw_numeric_field(fb, fonts, &fields[i]) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }
    if (selected) {
        fractus_size_u32 size;
        int fullscreen;
        char message[128];
        if (fractus_app_resolve_drawing_video_mode(&state->config, &size, &fullscreen) != FRACTUS_STATUS_OK)
            return FRACTUS_STATUS_ERROR;
        uint64_t now = fractus_platform_get_ticks_ms(&state->platform);
        if (now >= state->animation_budget_refresh) {
            state->animation_budget = fractus_julia_cache_budget();
            state->animation_budget_refresh = now + 1000;
        }
        int32_t seconds = a->seconds;
        if (fields[count].editing) (void)fractus_ui_numeric_field_get_int(&fields[count], &seconds);
        const uint64_t required = fractus_julia_frame_bytes(size) * seconds * FRACTUS_JULIA_FPS;
        const uint64_t budget = state->animation_budget;
        if (!a->repeat) {
            snprintf(message, sizeof(message), "Sin repetición no se guardan fotogramas en memoria.");
        } else {
            snprintf(message, sizeof(message), "%ux%u   Ciclo: %llu MiB   Límite: %llu MiB%s",
                (unsigned)size.width, (unsigned)size.height,
                (unsigned long long)((required + 1048575) / 1048576),
                (unsigned long long)(budget / 1048576),
                !budget ? "   Sin caché" : required > budget ? "   Caché parcial" : "");
        }
        if (fractus_ui_draw_text_centered(fb, fonts, FRACTUS_FONT_SMALL, X + 185, Y + bottom - 18,
                0u, message) != FRACTUS_STATUS_OK) return FRACTUS_STATUS_ERROR;
    }
    fractus_app_build_options_from_entries(options, entries, buttons);
    for (int i = first_button; i < buttons; ++i) {
        if (entries[i].text_color == 7u || (selected && i <= ELLIPTICAL)) {
            options[i].bounds = (fractus_rect_i32){0};
        }
    }
    for (int row = 0; row < rows; ++row) {
        int y = Y + duration + 26 + 26 * row;
        if (fractus_ui_draw_text_left(fb, fonts, FRACTUS_FONT_SMALL, X + 15, y + 5, 0u,
                                      choices[row].label) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
        for (int column = 0; column < 2; ++column) {
            int index = 2 * row + column;
            radios[index].bounds = (fractus_rect_i32){X + 189 + 80 * column, y, column ? 86 : 80, 20};
            radios[index].label = choices[row].alternatives[column];
            options[buttons + index].bounds = radios[index].bounds;
        }
    }
    int active = fractus_ui_active_menu_index(ui, options, total);
    for (int row = 0; row < rows; ++row) {
        if (fractus_ui_draw_radio_list(fb, fonts, &radios[2 * row], 2,
                                       *choices[row].value != choices[row].left_value,
                                       active - buttons - 2 * row) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }
    for (int i = first_button; i < buttons; ++i) {
        if (selector && (i == PREVIOUS || i == NEXT)) {
            continue;
        }
        int pressed = selected && i <= ELLIPTICAL ? i == (int)path : i == active;
        if (fractus_ui_draw_button(fb, fonts, &entries[i], pressed) != FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_ERROR;
        }
    }

    if (selector && selected && ui->key_press_pending && ui->key_pressed == FRACTUS_PLATFORM_KEY_ESCAPE) {
        for (int i = 0; i <= count; ++i) {
            if (fields[i].editing) {
                fractus_ui_numeric_field_cancel_edit(&fields[i]);
            }
        }
        state->animation_page = FRACTUS_JULIA_PATH_COUNT;
        ui->active_menu_valid = 0;
        return FRACTUS_STATUS_OK;
    }

    for (int i = 0; selected && i <= count; ++i) {
        if (fields[i].editing) {
            int accepted = 0;
            if (ui->press_pending && ui->press_event.buttons.left) {
                store_field(path, a, i, count, &fields[i]);
                fields[i].editing = 0;
            } else {
                fractus_ui_numeric_field_handle_input(&fields[i], ui, fonts, &accepted, NULL);
                if (accepted) {
                    store_field(path, a, i, count, &fields[i]);
                }
                return FRACTUS_STATUS_OK;
            }
        }
    }
    if (ui->release_pending && ui->release_event.buttons.left) {
        for (int i = 0; selected && i <= count; ++i) {
            if (fractus_ui_point_in_rect(ui->release_event.position, fields[i].bounds)) {
                fractus_ui_numeric_field_begin_edit(&fields[i]);
                return FRACTUS_STATUS_OK;
            }
        }
    }
    if (!fractus_ui_menu(ui, options, total, &action, &cancelled)) {
        return FRACTUS_STATUS_OK;
    }
    if (cancelled || action == CANCEL) {
        state->view = selector ? state->animation_return_view : FRACTUS_APP_VIEW_MAIN_MENU;
    } else if (selector && selected && action == SAVE) {
        fractus_app_start_julia_playback(state);
    } else if (!selector && action == PREVIOUS) {
        if (path == FRACTUS_JULIA_LINEAR) {
            state->view = FRACTUS_APP_VIEW_FRACTALS_PLASMA_CONFIG;
        } else {
            --state->animation_page;
        }
    } else if (action == NEXT && !selector && path < FRACTUS_JULIA_ELLIPTICAL) {
        ++state->animation_page;
    } else if (!selector && action == SAVE) {
        fractus_app_save_fractals_default_config(&state->config, &state->config_draft,
            &state->core.drawing_framebuffer, &state->mandelbrot_params, &state->mandelbrot_dem_params,
            &state->julia_params, &state->julia_dem_params, &state->biomorph_params,
            &state->plasma_rectangular_params, &state->plasma_circular_params,
            &state->plasma_fractint_params, state->cfg_path);
        state->view = FRACTUS_APP_VIEW_MAIN_MENU;
    } else if (!selected && action >= LINEAR && action <= ELLIPTICAL) {
        state->animation_page = (fractus_julia_path)(action - LINEAR);
    } else if (action >= buttons && action < total) {
        int index = action - buttons;
        const playback_choice *choice = &choices[index / 2];
        *choice->value = index % 2 ? !choice->left_value : choice->left_value;
    } else if (action >= STEPPERS) {
        step_field(path, a, (action - STEPPERS) / 2, count, (action - STEPPERS) % 2 ? 1 : -1);
    }
    return FRACTUS_STATUS_OK;
}
