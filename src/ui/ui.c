#include "ui/ui.h"

#include "platform/graphics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

fractus_status fractus_ui_init(fractus_ui_context *ui, fractus_size_u32 logical_size)
{
    if (ui == NULL || logical_size.width == 0u || logical_size.height == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    ui->logical_size = logical_size;
    ui->pointer_position.x = 0;
    ui->pointer_position.y = 0;
    ui->buttons_down.left = 0;
    ui->buttons_down.right = 0;
    ui->press_event.position = ui->pointer_position;
    ui->press_event.buttons = ui->buttons_down;
    ui->release_event.position = ui->pointer_position;
    ui->release_event.buttons = ui->buttons_down;
    ui->key_pressed = 0u;
    ui->key_released = 0u;
    ui->text_input[0] = '\0';
    ui->active_menu_index = -1;
    ui->active_menu_valid = 0;
    ui->quit_requested = 0;
    ui->press_pending = 0;
    ui->release_pending = 0;
    ui->wheel_delta = 0;
    ui->key_press_pending = 0;
    ui->key_press_repeat = 0;
    ui->key_release_pending = 0;
    ui->text_input_pending = 0;
    ui->initialized = 1;
    return FRACTUS_STATUS_OK;
}

void fractus_ui_shutdown(fractus_ui_context *ui)
{
    if (ui == NULL) {
        return;
    }

    ui->initialized = 0;
    ui->logical_size.width = 0u;
    ui->logical_size.height = 0u;
    ui->pointer_position.x = 0;
    ui->pointer_position.y = 0;
    ui->buttons_down.left = 0;
    ui->buttons_down.right = 0;
    ui->press_pending = 0;
    ui->release_pending = 0;
    ui->wheel_delta = 0;
    ui->key_press_pending = 0;
    ui->key_press_repeat = 0;
    ui->key_release_pending = 0;
    ui->text_input_pending = 0;
    ui->active_menu_index = -1;
    ui->active_menu_valid = 0;
    ui->quit_requested = 0;
}

void fractus_ui_begin_frame(fractus_ui_context *ui)
{
    if (ui == NULL || !ui->initialized) {
        return;
    }

    ui->press_pending = 0;
    ui->release_pending = 0;
    ui->wheel_delta = 0;
    ui->key_press_pending = 0;
    ui->key_press_repeat = 0;
    ui->key_release_pending = 0;
    ui->key_pressed = 0u;
    ui->key_released = 0u;
    ui->text_input_pending = 0;
    ui->text_input[0] = '\0';
}

int fractus_ui_point_in_rect(fractus_point_i32 point, fractus_rect_i32 rect)
{
    return point.x >= rect.x &&
           point.y >= rect.y &&
           point.x < rect.x + rect.width &&
           point.y < rect.y + rect.height;
}

fractus_status fractus_ui_handle_platform_event(
    fractus_ui_context *ui,
    const fractus_platform_event *event)
{
    if (ui == NULL || event == NULL || !ui->initialized) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    switch (event->type) {
    case FRACTUS_PLATFORM_EVENT_QUIT:
        ui->quit_requested = 1;
        break;
    case FRACTUS_PLATFORM_EVENT_WINDOW_RESIZED:
        ui->logical_size = event->data.window_resized.size;
        break;
    case FRACTUS_PLATFORM_EVENT_MOUSE_MOVED:
        ui->pointer_position = event->data.mouse_move.position;
        break;
    case FRACTUS_PLATFORM_EVENT_MOUSE_WHEEL:
        ui->wheel_delta += event->data.mouse_wheel.vertical;
        break;
    case FRACTUS_PLATFORM_EVENT_MOUSE_BUTTON_DOWN:
        ui->pointer_position = event->data.mouse_button.position;
        ui->press_event.position = ui->pointer_position;
        ui->press_event.buttons.left = (event->data.mouse_button.button == 1u);
        ui->press_event.buttons.right = (event->data.mouse_button.button == 3u);
        if (ui->press_event.buttons.left) {
            ui->buttons_down.left = 1;
        }
        if (ui->press_event.buttons.right) {
            ui->buttons_down.right = 1;
        }
        ui->press_pending = 1;
        break;
    case FRACTUS_PLATFORM_EVENT_MOUSE_BUTTON_UP:
        ui->pointer_position = event->data.mouse_button.position;
        ui->release_event.position = ui->pointer_position;
        ui->release_event.buttons.left = (event->data.mouse_button.button == 1u);
        ui->release_event.buttons.right = (event->data.mouse_button.button == 3u);
        if (ui->release_event.buttons.left) {
            ui->buttons_down.left = 0;
        }
        if (ui->release_event.buttons.right) {
            ui->buttons_down.right = 0;
        }
        ui->release_pending = 1;
        break;
    case FRACTUS_PLATFORM_EVENT_KEY_DOWN:
        ui->key_pressed = event->data.key.keycode;
        ui->key_press_pending = 1;
        ui->key_press_repeat = event->data.key.repeat;
        break;
    case FRACTUS_PLATFORM_EVENT_KEY_UP:
        ui->key_released = event->data.key.keycode;
        ui->key_release_pending = 1;
        break;
    case FRACTUS_PLATFORM_EVENT_TEXT_INPUT:
        snprintf(ui->text_input, sizeof(ui->text_input), "%s", event->data.text_input.text);
        ui->text_input_pending = 1;
        break;
    default:
        break;
    }

    return FRACTUS_STATUS_OK;
}

int fractus_ui_menu(
    fractus_ui_context *ui,
    const fractus_ui_menu_option *options,
    size_t option_count,
    int *selected_index,
    int *cancelled)
{
    size_t i;

    if (selected_index != NULL) {
        *selected_index = -1;
    }

    if (cancelled != NULL) {
        *cancelled = 0;
    }

    if (ui == NULL || options == NULL || option_count == 0u || !ui->initialized) {
        return 0;
    }

    if (cancelled != NULL &&
        (ui->quit_requested || (ui->key_press_pending && ui->key_pressed == 27u))) {
        *cancelled = 1;
        return 1;
    }

    if (ui->press_pending && ui->press_event.buttons.right) {
        if (cancelled != NULL) {
            *cancelled = 1;
        }
        ui->active_menu_valid = 0;
        ui->active_menu_index = -1;
        return 1;
    }

    if (ui->press_pending && ui->press_event.buttons.left) {
        ui->active_menu_valid = 0;
        ui->active_menu_index = -1;

        for (i = 0u; i < option_count; ++i) {
            if (fractus_ui_point_in_rect(ui->press_event.position, options[i].bounds)) {
                ui->active_menu_valid = 1;
                ui->active_menu_index = (int)i;
                break;
            }
        }
    }

    if (ui->release_pending && ui->release_event.buttons.left) {
        if (ui->active_menu_valid &&
            ui->active_menu_index >= 0 &&
            (size_t)ui->active_menu_index < option_count &&
            fractus_ui_point_in_rect(
                ui->release_event.position,
                options[ui->active_menu_index].bounds)) {
            if (selected_index != NULL) {
                *selected_index = ui->active_menu_index;
            }

            ui->active_menu_valid = 0;
            ui->active_menu_index = -1;
            return 1;
        }

        ui->active_menu_valid = 0;
        ui->active_menu_index = -1;
    }

    return 0;
}

int fractus_ui_active_menu_index(
    const fractus_ui_context *ui,
    const fractus_ui_menu_option *options,
    size_t option_count)
{
    if (ui == NULL ||
        options == NULL ||
        !ui->active_menu_valid ||
        ui->active_menu_index < 0 ||
        (size_t)ui->active_menu_index >= option_count) {
        return -1;
    }

    if (ui->buttons_down.left) {
        if (!fractus_ui_point_in_rect(ui->pointer_position, options[ui->active_menu_index].bounds)) {
            return -1;
        }
    } else if (ui->release_pending && ui->release_event.buttons.left) {
        if (!fractus_ui_point_in_rect(ui->release_event.position, options[ui->active_menu_index].bounds)) {
            return -1;
        }
    } else {
        return -1;
    }

    return ui->active_menu_index;
}
