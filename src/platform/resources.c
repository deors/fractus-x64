#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "platform/platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

fractus_status fractus_platform_get_resource_path(
    const fractus_platform_context *platform,
    const char *relative_path,
    char *buffer,
    size_t buffer_size)
{
    char *base_path;
    int written;

    size_t required_length;

    if (platform == NULL || !platform->initialized || relative_path == NULL || buffer == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    base_path = SDL_GetBasePath();
    if (base_path == NULL) {
        required_length = strlen(relative_path) + 1u;
        if (required_length > buffer_size) {
            return FRACTUS_STATUS_ERROR;
        }

        memcpy(buffer, relative_path, required_length);
        return FRACTUS_STATUS_OK;
    }

    written = snprintf(buffer, buffer_size, "%s%s", base_path, relative_path);
    SDL_free(base_path);

    if (written < 0 || (size_t)written >= buffer_size) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}
