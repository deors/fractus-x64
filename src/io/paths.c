#include "io/formats.h"

#if defined(_WIN32)
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *fractus_formats_search_prefixes[] = {"", "../", "../../", "../../../"};

int fractus_formats_file_exists(const char *path)
{
    FILE *file;

    if (path == NULL) {
        return 0;
    }

    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }

    fclose(file);
    return 1;
}

int fractus_formats_directory_exists(const char *path)
{
    if (path == NULL) {
        return 0;
    }

#if defined(_WIN32)
    {
        DWORD attributes = GetFileAttributesA(path);
        return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }
#else
    {
        struct stat path_stat;
        return stat(path, &path_stat) == 0 && S_ISDIR(path_stat.st_mode);
    }
#endif
}

char fractus_formats_ascii_lower(char value)
{
    if (value >= 'A' && value <= 'Z') {
        return (char)(value - 'A' + 'a');
    }

    return value;
}

int fractus_formats_has_extension(const char *name, const char *extension)
{
    size_t name_length;
    size_t extension_length;
    size_t i;

    if (name == NULL || extension == NULL) {
        return 0;
    }

    name_length = strlen(name);
    extension_length = strlen(extension);
    if (name_length < extension_length) {
        return 0;
    }

    for (i = 0u; i < extension_length; ++i) {
        if (fractus_formats_ascii_lower(name[name_length - extension_length + i]) !=
            fractus_formats_ascii_lower(extension[i])) {
            return 0;
        }
    }

    return 1;
}

fractus_status fractus_formats_copy_path(
    const char *source,
    char *destination,
    size_t destination_size)
{
    size_t length;

    if (source == NULL || destination == NULL || destination_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    length = strlen(source);
    if (length + 1u > destination_size) {
        return FRACTUS_STATUS_ERROR;
    }

    memcpy(destination, source, length + 1u);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_formats_join_directory_path(
    const char *directory,
    const char *file_name,
    char separator,
    char *buffer,
    size_t buffer_size)
{
    size_t directory_length;
    size_t file_name_length;
    size_t required_length;

    if (directory == NULL || file_name == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    directory_length = strlen(directory);
    file_name_length = strlen(file_name);
    required_length = directory_length + 1u + file_name_length + 1u;
    if (required_length > buffer_size) {
        return FRACTUS_STATUS_ERROR;
    }

    memcpy(buffer, directory, directory_length);
    buffer[directory_length] = separator;
    memcpy(buffer + directory_length + 1u, file_name, file_name_length + 1u);
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_formats_join_search_path(
    const char *prefix,
    const char *relative_path,
    char *buffer,
    size_t buffer_size)
{
    int written;

    if (prefix == NULL || relative_path == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    written = snprintf(buffer, buffer_size, "%s%s", prefix, relative_path);
    if (written < 0 || (size_t)written >= buffer_size) {
        return FRACTUS_STATUS_ERROR;
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_formats_get_parent_relative_path(
    const char *relative_path,
    char *buffer,
    size_t buffer_size)
{
    const char *last_slash;
    const char *last_backslash;
    const char *separator;
    size_t length;

    if (relative_path == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    last_slash = strrchr(relative_path, '/');
    last_backslash = strrchr(relative_path, '\\');
    separator = last_slash;
    if (last_backslash != NULL && (separator == NULL || last_backslash > separator)) {
        separator = last_backslash;
    }
    if (separator == NULL) {
        return fractus_formats_copy_path("", buffer, buffer_size);
    }

    length = (size_t)(separator - relative_path);
    if (length + 1u > buffer_size) {
        return FRACTUS_STATUS_ERROR;
    }

    memcpy(buffer, relative_path, length);
    buffer[length] = '\0';
    return FRACTUS_STATUS_OK;
}

fractus_status fractus_formats_resolve_path(
    const fractus_platform_context *platform,
    const char *relative_path,
    char *buffer,
    size_t buffer_size)
{
    size_t i;
    char candidate[512];

    if (platform == NULL || relative_path == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0u; i < sizeof(fractus_formats_search_prefixes) / sizeof(fractus_formats_search_prefixes[0]); ++i) {
        if (fractus_formats_join_search_path(fractus_formats_search_prefixes[i], relative_path, candidate, sizeof(candidate)) !=
            FRACTUS_STATUS_OK) {
            continue;
        }

        if (fractus_platform_get_resource_path(platform, candidate, buffer, buffer_size) == FRACTUS_STATUS_OK &&
            fractus_formats_file_exists(buffer)) {
            return FRACTUS_STATUS_OK;
        }
    }

    return FRACTUS_STATUS_ERROR;
}

fractus_status fractus_formats_resolve_directory(
    const fractus_platform_context *platform,
    const char *relative_path,
    char *buffer,
    size_t buffer_size)
{
    size_t i;
    char candidate[512];

    if (platform == NULL || relative_path == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    for (i = 0u; i < sizeof(fractus_formats_search_prefixes) / sizeof(fractus_formats_search_prefixes[0]); ++i) {
        if (fractus_formats_join_search_path(fractus_formats_search_prefixes[i], relative_path, candidate, sizeof(candidate)) !=
            FRACTUS_STATUS_OK) {
            continue;
        }

        if (fractus_platform_get_resource_path(platform, candidate, buffer, buffer_size) == FRACTUS_STATUS_OK &&
            fractus_formats_directory_exists(buffer)) {
            return FRACTUS_STATUS_OK;
        }
    }

    return FRACTUS_STATUS_ERROR;
}

fractus_status fractus_formats_resolve_write_path(
    const fractus_platform_context *platform,
    const char *relative_path,
    char *buffer,
    size_t buffer_size)
{
    char parent_relative_path[512];
    char candidate[512];
    char parent_candidate[512];
    char parent_path[512];
    size_t i;

    if (platform == NULL || relative_path == NULL || buffer == NULL || buffer_size == 0u) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_formats_resolve_path(platform, relative_path, buffer, buffer_size) == FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_OK;
    }

    if (fractus_formats_get_parent_relative_path(relative_path, parent_relative_path, sizeof(parent_relative_path)) !=
        FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    for (i = 0u; i < sizeof(fractus_formats_search_prefixes) / sizeof(fractus_formats_search_prefixes[0]); ++i) {
        if (fractus_formats_join_search_path(fractus_formats_search_prefixes[i], relative_path, candidate, sizeof(candidate)) !=
            FRACTUS_STATUS_OK) {
            continue;
        }

        if (parent_relative_path[0] == '\0') {
            if (fractus_formats_copy_path(fractus_formats_search_prefixes[i], parent_candidate, sizeof(parent_candidate)) !=
                FRACTUS_STATUS_OK) {
                continue;
            }
        } else if (fractus_formats_join_search_path(
                fractus_formats_search_prefixes[i],
                parent_relative_path,
                parent_candidate,
                sizeof(parent_candidate)) != FRACTUS_STATUS_OK) {
            continue;
        }

        if (fractus_platform_get_resource_path(platform, parent_candidate, parent_path, sizeof(parent_path)) == FRACTUS_STATUS_OK &&
            fractus_formats_directory_exists(parent_path) &&
            fractus_platform_get_resource_path(platform, candidate, buffer, buffer_size) == FRACTUS_STATUS_OK) {
            return FRACTUS_STATUS_OK;
        }
    }

    return FRACTUS_STATUS_ERROR;
}
