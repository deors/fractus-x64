#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "platform/platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fractus_platform_translate_event(
    const SDL_Event *sdl_event,
    fractus_platform_event *event)
{
    event->type = FRACTUS_PLATFORM_EVENT_NONE;
    memset(&event->data, 0, sizeof(event->data));

    switch (sdl_event->type) {
    case SDL_QUIT:
        event->type = FRACTUS_PLATFORM_EVENT_QUIT;
        return 1;
    case SDL_WINDOWEVENT:
        if (sdl_event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
            sdl_event->window.event == SDL_WINDOWEVENT_RESIZED) {
            event->type = FRACTUS_PLATFORM_EVENT_WINDOW_RESIZED;
            event->data.window_resized.size.width = (uint32_t)sdl_event->window.data1;
            event->data.window_resized.size.height = (uint32_t)sdl_event->window.data2;
            return 1;
        }
        return 0;
    case SDL_MOUSEMOTION:
        event->type = FRACTUS_PLATFORM_EVENT_MOUSE_MOVED;
        event->data.mouse_move.position.x = sdl_event->motion.x;
        event->data.mouse_move.position.y = sdl_event->motion.y;
        return 1;
    case SDL_MOUSEBUTTONDOWN:
        event->type = FRACTUS_PLATFORM_EVENT_MOUSE_BUTTON_DOWN;
        event->data.mouse_button.position.x = sdl_event->button.x;
        event->data.mouse_button.position.y = sdl_event->button.y;
        event->data.mouse_button.button = sdl_event->button.button;
        return 1;
    case SDL_MOUSEBUTTONUP:
        event->type = FRACTUS_PLATFORM_EVENT_MOUSE_BUTTON_UP;
        event->data.mouse_button.position.x = sdl_event->button.x;
        event->data.mouse_button.position.y = sdl_event->button.y;
        event->data.mouse_button.button = sdl_event->button.button;
        return 1;
    case SDL_MOUSEWHEEL:
        event->type = FRACTUS_PLATFORM_EVENT_MOUSE_WHEEL;
        event->data.mouse_wheel.vertical = (int32_t)sdl_event->wheel.y;
        if (sdl_event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
            event->data.mouse_wheel.vertical = -event->data.mouse_wheel.vertical;
        }
        return event->data.mouse_wheel.vertical != 0;
    case SDL_KEYDOWN:
        event->type = FRACTUS_PLATFORM_EVENT_KEY_DOWN;
        event->data.key.keycode = (uint32_t)sdl_event->key.keysym.sym;
        event->data.key.repeat = sdl_event->key.repeat != 0;
        return 1;
    case SDL_KEYUP:
        event->type = FRACTUS_PLATFORM_EVENT_KEY_UP;
        event->data.key.keycode = (uint32_t)sdl_event->key.keysym.sym;
        event->data.key.repeat = 0;
        return 1;
    case SDL_TEXTINPUT:
        event->type = FRACTUS_PLATFORM_EVENT_TEXT_INPUT;
        snprintf(event->data.text_input.text, sizeof(event->data.text_input.text), "%s", sdl_event->text.text);
        return 1;
    default:
        return 0;
    }
}

fractus_status fractus_platform_poll_event(
    fractus_platform_context *platform,
    fractus_platform_event *event,
    int *has_event)
{
    SDL_Event sdl_event;

    if (platform == NULL || event == NULL || has_event == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (!platform->initialized) {
        return FRACTUS_STATUS_ERROR;
    }

    *has_event = 0;

    while (SDL_PollEvent(&sdl_event) != 0) {
        if (fractus_platform_translate_event(&sdl_event, event)) {
            *has_event = 1;
            return FRACTUS_STATUS_OK;
        }
    }

    event->type = FRACTUS_PLATFORM_EVENT_NONE;
    return FRACTUS_STATUS_OK;
}

void fractus_platform_pump_events(fractus_platform_context *platform)
{
    if (platform == NULL || !platform->initialized) {
        return;
    }

    SDL_PumpEvents();
}

int fractus_platform_consume_escape(fractus_platform_context *platform, int *still_held)
{
    SDL_Event kept[64];
    int kept_count = 0;
    int seen_down = 0;
    int index;
    const uint8_t *keys;

    if (still_held != NULL) {
        *still_held = 0;
    }
    if (platform == NULL || !platform->initialized) {
        return 0;
    }

    for (;;) {
        SDL_Event batch[16];
        int count = SDL_PeepEvents(batch, 16, SDL_GETEVENT, SDL_KEYDOWN, SDL_KEYUP);
        int batch_index;

        int stop = 0;

        if (count <= 0) {
            break;
        }
        for (batch_index = 0; batch_index < count; ++batch_index) {
            if (batch[batch_index].key.keysym.sym == SDLK_ESCAPE) {
                if (batch[batch_index].type == SDL_KEYDOWN) {
                    seen_down = 1;
                }
            } else if (kept_count < (int)(sizeof(kept) / sizeof(kept[0]))) {
                kept[kept_count++] = batch[batch_index];
            } else {
                SDL_PushEvent(&batch[batch_index]);
                stop = 1;
            }
        }
        if (stop || count < 16) {
            break;
        }
    }

    for (index = 0; index < kept_count; ++index) {
        SDL_PushEvent(&kept[index]);
    }

    keys = SDL_GetKeyboardState(NULL);
    if (keys != NULL && keys[SDL_SCANCODE_ESCAPE] != 0u) {
        seen_down = 1;
        if (still_held != NULL) {
            *still_held = 1;
        }
    }
    return seen_down;
}
