#include "app/file_browser.h"
#include "app/files.h"
#include "app/config.h"
#include "io/formats.h"

#if defined(_WIN32)
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

#include <stdio.h>
#include <string.h>

void fractus_app_sort_palette_files(
    fractus_app_palette_file *files,
    size_t count)
{
    size_t i;
    size_t j;

    if (files == NULL) {
        return;
    }

    for (i = 0u; i < count; ++i) {
        for (j = i + 1u; j < count; ++j) {
            size_t k;
            int swap = 0;

            for (k = 0u; files[i].label[k] != '\0' || files[j].label[k] != '\0'; ++k) {
                char left = fractus_formats_ascii_lower(files[i].label[k]);
                char right = fractus_formats_ascii_lower(files[j].label[k]);

                if (left < right) {
                    break;
                }

                if (left > right) {
                    swap = 1;
                    break;
                }
            }

            if (swap) {
                fractus_app_palette_file temporary = files[i];
                files[i] = files[j];
                files[j] = temporary;
            }
        }
    }
}

void fractus_app_sort_graphic_files(
    fractus_app_graphic_file *files,
    size_t count)
{
    size_t i;
    size_t j;

    if (files == NULL) {
        return;
    }

    for (i = 0u; i < count; ++i) {
        for (j = i + 1u; j < count; ++j) {
            size_t k;
            int swap = 0;

            for (k = 0u; files[i].label[k] != '\0' || files[j].label[k] != '\0'; ++k) {
                char left = fractus_formats_ascii_lower(files[i].label[k]);
                char right = fractus_formats_ascii_lower(files[j].label[k]);

                if (left < right) {
                    break;
                }

                if (left > right) {
                    swap = 1;
                    break;
                }
            }

            if (swap) {
                fractus_app_graphic_file temporary = files[i];
                files[i] = files[j];
                files[j] = temporary;
            }
        }
    }
}

size_t fractus_app_list_graphic_files(
    const fractus_platform_context *platform,
    fractus_app_graphic_file *files,
    size_t capacity)
{
    char graphic_directory[512];
    size_t count = 0u;

    if (platform == NULL || files == NULL || capacity == 0u) {
        return 0u;
    }

    if (fractus_formats_resolve_directory(platform, "dibujos", graphic_directory, sizeof(graphic_directory)) != FRACTUS_STATUS_OK) {
        fractus_app_log("graphic: dibujos directory not found");
        return 0u;
    }

#if defined(_WIN32)
    {
        WIN32_FIND_DATAA find_data;
        HANDLE find_handle;
        char search_path[512];

        if (fractus_formats_join_directory_path(
                graphic_directory,
                "*.*",
                '\\',
                search_path,
                sizeof(search_path)) != FRACTUS_STATUS_OK) {
            return 0u;
        }

        find_handle = FindFirstFileA(search_path, &find_data);
        if (find_handle == INVALID_HANDLE_VALUE) {
            return 0u;
        }

        do {
            if ((find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                continue;
            }

            if (!fractus_formats_has_extension(find_data.cFileName, ".drsg") &&
                !fractus_formats_has_extension(find_data.cFileName, ".png") &&
                !fractus_formats_has_extension(find_data.cFileName, ".bmp")) {
                continue;
            }

            if (count >= capacity) {
                break;
            }

            if (fractus_formats_copy_path(find_data.cFileName, files[count].label, sizeof(files[count].label)) != FRACTUS_STATUS_OK ||
                fractus_formats_join_directory_path(
                    graphic_directory,
                    find_data.cFileName,
                    '/',
                    files[count].path,
                    sizeof(files[count].path)) != FRACTUS_STATUS_OK) {
                continue;
            }
            ++count;
        } while (FindNextFileA(find_handle, &find_data) != 0);

        FindClose(find_handle);
    }
#else
    {
        DIR *directory = opendir(graphic_directory);
        struct dirent *entry;

        if (directory == NULL) {
            return 0u;
        }

        while ((entry = readdir(directory)) != NULL) {
            if (count >= capacity) {
                break;
            }

            if (!fractus_formats_has_extension(entry->d_name, ".drsg") &&
                !fractus_formats_has_extension(entry->d_name, ".png") &&
                !fractus_formats_has_extension(entry->d_name, ".bmp")) {
                continue;
            }

            if (fractus_formats_copy_path(entry->d_name, files[count].label, sizeof(files[count].label)) != FRACTUS_STATUS_OK ||
                fractus_formats_join_directory_path(
                    graphic_directory,
                    entry->d_name,
                    '/',
                    files[count].path,
                    sizeof(files[count].path)) != FRACTUS_STATUS_OK) {
                continue;
            }
            ++count;
        }

        closedir(directory);
    }
#endif

    fractus_app_sort_graphic_files(files, count);
    return count;
}

size_t fractus_app_list_palette_files(
    const fractus_platform_context *platform,
    fractus_app_palette_file *files,
    size_t capacity)
{
    char palette_directory[512];
    size_t count = 0u;

    if (platform == NULL || files == NULL || capacity == 0u) {
        return 0u;
    }

    if (fractus_formats_resolve_directory(platform, "paletas", palette_directory, sizeof(palette_directory)) != FRACTUS_STATUS_OK) {
        fractus_app_log("palette: paletas directory not found");
        return 0u;
    }

#if defined(_WIN32)
    {
        WIN32_FIND_DATAA find_data;
        HANDLE find_handle;
        char search_path[512];

        if (fractus_formats_join_directory_path(
                palette_directory,
                "*.drsp",
                '\\',
                search_path,
                sizeof(search_path)) != FRACTUS_STATUS_OK) {
            return 0u;
        }

        find_handle = FindFirstFileA(search_path, &find_data);
        if (find_handle == INVALID_HANDLE_VALUE) {
            return 0u;
        }

        do {
            if ((find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                continue;
            }

            if (count >= capacity) {
                break;
            }

            if (fractus_formats_copy_path(find_data.cFileName, files[count].label, sizeof(files[count].label)) != FRACTUS_STATUS_OK ||
                fractus_formats_join_directory_path(
                    palette_directory,
                    find_data.cFileName,
                    '/',
                    files[count].path,
                    sizeof(files[count].path)) != FRACTUS_STATUS_OK) {
                continue;
            }
            ++count;
        } while (FindNextFileA(find_handle, &find_data) != 0);

        FindClose(find_handle);
    }
#else
    {
        DIR *directory = opendir(palette_directory);
        struct dirent *entry;

        if (directory == NULL) {
            return 0u;
        }

        while ((entry = readdir(directory)) != NULL) {
            if (count >= capacity) {
                break;
            }

            if (!fractus_formats_has_extension(entry->d_name, ".drsp")) {
                continue;
            }

            if (fractus_formats_copy_path(entry->d_name, files[count].label, sizeof(files[count].label)) != FRACTUS_STATUS_OK ||
                fractus_formats_join_directory_path(
                    palette_directory,
                    entry->d_name,
                    '/',
                    files[count].path,
                    sizeof(files[count].path)) != FRACTUS_STATUS_OK) {
                continue;
            }
            ++count;
        }

        closedir(directory);
    }
#endif

    fractus_app_sort_palette_files(files, count);
    return count;
}

static const int32_t browser_x0 = 170;
static const int32_t browser_y0 = 76;

static size_t fractus_app_build_palette_load_entries(
    fractus_app_menu_entry *entries,
    size_t capacity,
    const fractus_app_palette_file *files,
    size_t file_count,
    size_t page,
    size_t *visible_file_count)
{
    const int32_t x0 = browser_x0;
    const int32_t y0 = browser_y0;
    size_t i;
    size_t first_file;
    size_t visible_count;
    int has_previous;
    int has_next;
    int32_t y;

    if (entries == NULL || files == NULL || visible_file_count == NULL || capacity < FRACTUS_APP_PALETTE_FILE_PAGE_SIZE + 3u) {
        return 0u;
    }

    first_file = page * FRACTUS_APP_PALETTE_FILE_PAGE_SIZE;
    if (first_file > file_count) {
        first_file = file_count;
    }

    visible_count = file_count - first_file;
    if (visible_count > FRACTUS_APP_PALETTE_FILE_PAGE_SIZE) {
        visible_count = FRACTUS_APP_PALETTE_FILE_PAGE_SIZE;
    }

    y = y0 + 48;
    for (i = 0u; i < visible_count; ++i) {
        fractus_app_set_button(&entries[i], x0 + 15, y, x0 + 285, y + 20, 8u, 0u, files[first_file + i].label);
        y += 24;
    }

    has_previous = page > 0u;
    has_next = first_file + visible_count < file_count;
    fractus_app_set_button(&entries[visible_count], x0 + 15, y0 + 298, x0 + 55, y0 + 318, 8u, has_previous ? 0u : 7u, "<");
    fractus_app_set_button(&entries[visible_count + 1u], x0 + 100, y0 + 298, x0 + 200, y0 + 318, 0u, 15u, "Cancelar");
    fractus_app_set_button(&entries[visible_count + 2u], x0 + 245, y0 + 298, x0 + 285, y0 + 318, 8u, has_next ? 0u : 7u, ">");
    *visible_file_count = visible_count;
    return visible_count + 3u;
}

static size_t fractus_app_build_graphic_load_entries(
    fractus_app_menu_entry *entries,
    size_t capacity,
    const fractus_app_graphic_file *files,
    size_t file_count,
    size_t page,
    size_t *visible_file_count)
{
    const int32_t x0 = browser_x0;
    const int32_t y0 = browser_y0;
    size_t first_file;
    size_t visible_count;
    size_t i;
    int has_previous;
    int has_next;
    int32_t y;

    if (entries == NULL || files == NULL || visible_file_count == NULL || capacity < FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE + 3u) {
        return 0u;
    }

    first_file = page * FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE;
    if (first_file > file_count) {
        first_file = file_count;
    }

    visible_count = file_count - first_file;
    if (visible_count > FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE) {
        visible_count = FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE;
    }

    y = y0 + 48;
    for (i = 0u; i < visible_count; ++i) {
        fractus_app_set_button(&entries[i], x0 + 15, y, x0 + 285, y + 20, 8u, 0u, files[first_file + i].label);
        y += 24;
    }

    has_previous = page > 0u;
    has_next = first_file + visible_count < file_count;
    fractus_app_set_button(&entries[visible_count], x0 + 15, y0 + 298, x0 + 55, y0 + 318, 8u, has_previous ? 0u : 7u, "<");
    fractus_app_set_button(&entries[visible_count + 1u], x0 + 100, y0 + 298, x0 + 200, y0 + 318, 0u, 15u, "Cancelar");
    fractus_app_set_button(&entries[visible_count + 2u], x0 + 245, y0 + 298, x0 + 285, y0 + 318, 8u, has_next ? 0u : 7u, ">");
    *visible_file_count = visible_count;
    return visible_count + 3u;
}

static fractus_status fractus_app_render_file_load(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *title,
    const char *help,
    const char *empty_message,
    const fractus_app_menu_entry *entries,
    size_t entry_count,
    size_t file_count,
    int active_index)
{
    const int32_t x0 = browser_x0;
    const int32_t y0 = browser_y0;

    if (framebuffer == NULL || fonts == NULL || title == NULL || help == NULL || empty_message == NULL || entries == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (fractus_app_render_main_menu(framebuffer, fonts, -1) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_window(framebuffer, x0, y0, x0 + 299, y0 + 328) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_ARIAL, x0 + 150, y0 + 4, 15u, title) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_text_centered(framebuffer, fonts, FRACTUS_FONT_SMALL, x0 + 150, y0 + 30, 0u, help) != FRACTUS_STATUS_OK ||
        fractus_ui_draw_button_list(framebuffer, fonts, entries, entry_count, active_index) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    if (file_count == 0u) {
        return fractus_ui_draw_text_centered(
            framebuffer,
            fonts,
            FRACTUS_FONT_SMALL,
            320,
            240,
            0u,
            empty_message);
    }

    return FRACTUS_STATUS_OK;
}

static fractus_status fractus_app_render_palette_load(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *title,
    const char *help,
    const fractus_app_menu_entry *entries,
    size_t entry_count,
    size_t file_count,
    int active_index)
{
    return fractus_app_render_file_load(
        framebuffer,
        fonts,
        title,
        help,
        "No hay ficheros .drsp disponibles.",
        entries,
        entry_count,
        file_count,
        active_index);
}

static fractus_status fractus_app_render_graphic_load(
    fractus_framebuffer *framebuffer,
    const fractus_font_library *fonts,
    const char *title,
    const char *help,
    const fractus_app_menu_entry *entries,
    size_t entry_count,
    size_t file_count,
    int active_index)
{
    return fractus_app_render_file_load(
        framebuffer,
        fonts,
        title,
        help,
        "No hay ficheros .drsg, .png o .bmp.",
        entries,
        entry_count,
        file_count,
        active_index);
}

fractus_status fractus_app_run_load_graphic_view(
    fractus_framebuffer *ui_framebuffer,
    fractus_framebuffer *drawing_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const fractus_app_graphic_file *graphic_files,
    size_t graphic_file_count,
    size_t *graphic_file_page,
    fractus_config *config,
    const char *cfg_path,
    fractus_graphic_metadata *loaded_metadata,
    int *has_loaded_metadata,
    fractus_app_view *view)
{
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    size_t dialog_entry_count;
    size_t visible_file_count;
    size_t first_file;
    int selected_menu = -1;
    int cancelled = 0;

    if (ui_framebuffer == NULL || drawing_framebuffer == NULL || fonts == NULL || ui == NULL ||
        graphic_files == NULL || graphic_file_page == NULL || config == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (graphic_file_count == 0u) {
        *graphic_file_page = 0u;
    } else if (*graphic_file_page * FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE >= graphic_file_count) {
        *graphic_file_page = (graphic_file_count - 1u) / FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE;
    }

    dialog_entry_count = fractus_app_build_graphic_load_entries(
        dialog_entries,
        FRACTUS_APP_ARRAY_COUNT(dialog_entries),
        graphic_files,
        graphic_file_count,
        *graphic_file_page,
        &visible_file_count);
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    first_file = *graphic_file_page * FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE;

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_graphic_load(
            ui_framebuffer,
            fonts,
            "Cargar un dibujo",
            "Seleccione un .drsg, .png o .bmp de dibujos.",
            dialog_entries,
            dialog_entry_count,
            visible_file_count,
            fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones de botones. */
    if (fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == (int)visible_file_count + 1) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == (int)visible_file_count) {
            if (*graphic_file_page > 0u) {
                --(*graphic_file_page);
            }
        } else if (selected_menu == (int)visible_file_count + 2) {
            if (first_file + visible_file_count < graphic_file_count) {
                ++(*graphic_file_page);
            }
        } else if (selected_menu >= 0 && (size_t)selected_menu < visible_file_count) {
            if (fractus_app_load_graphic_into_state_ex(
                    graphic_files[first_file + (size_t)selected_menu].path,
                    drawing_framebuffer,
                    config,
                    cfg_path,
                    loaded_metadata,
                    has_loaded_metadata) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: loading selected graphic failed");
                *view = FRACTUS_APP_VIEW_MAIN_MENU;
            } else {
                *view = FRACTUS_APP_VIEW_GRAPHIC;
            }
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_load_palette_view(
    fractus_framebuffer *ui_framebuffer,
    fractus_framebuffer *drawing_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const fractus_app_palette_file *palette_files,
    size_t palette_file_count,
    size_t *palette_file_page,
    fractus_config *config,
    const char *cfg_path,
    fractus_app_view *view)
{
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    size_t dialog_entry_count;
    size_t visible_file_count;
    size_t first_file;
    int selected_menu = -1;
    int cancelled = 0;

    if (ui_framebuffer == NULL || drawing_framebuffer == NULL || fonts == NULL || ui == NULL ||
        palette_files == NULL || palette_file_page == NULL || config == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (palette_file_count == 0u) {
        *palette_file_page = 0u;
    } else if (*palette_file_page * FRACTUS_APP_PALETTE_FILE_PAGE_SIZE >= palette_file_count) {
        *palette_file_page = (palette_file_count - 1u) / FRACTUS_APP_PALETTE_FILE_PAGE_SIZE;
    }

    dialog_entry_count = fractus_app_build_palette_load_entries(
        dialog_entries,
        FRACTUS_APP_ARRAY_COUNT(dialog_entries),
        palette_files,
        palette_file_count,
        *palette_file_page,
        &visible_file_count);
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    first_file = *palette_file_page * FRACTUS_APP_PALETTE_FILE_PAGE_SIZE;

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_load(
            ui_framebuffer,
            fonts,
            "Cargar una paleta",
            "Seleccione un fichero .drsp de la carpeta paletas.",
            dialog_entries,
            dialog_entry_count,
            visible_file_count,
            fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones de botones. */
    if (fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == (int)visible_file_count + 1) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == (int)visible_file_count) {
            if (*palette_file_page > 0u) {
                --(*palette_file_page);
            }
        } else if (selected_menu == (int)visible_file_count + 2) {
            if (first_file + visible_file_count < palette_file_count) {
                ++(*palette_file_page);
            }
        } else if (selected_menu >= 0 && (size_t)selected_menu < visible_file_count) {
            if (fractus_app_load_palette_into_state(
                    palette_files[first_file + (size_t)selected_menu].path,
                    drawing_framebuffer,
                    config,
                    cfg_path) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: loading selected palette failed");
            }

            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_load_graphic_palette_view(
    fractus_framebuffer *ui_framebuffer,
    fractus_framebuffer *drawing_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const fractus_app_graphic_file *graphic_files,
    size_t graphic_file_count,
    size_t *graphic_file_page,
    fractus_config *config,
    const char *cfg_path,
    fractus_app_view *view)
{
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    size_t dialog_entry_count;
    size_t visible_file_count;
    size_t first_file;
    int selected_menu = -1;
    int cancelled = 0;

    if (ui_framebuffer == NULL || drawing_framebuffer == NULL || fonts == NULL || ui == NULL ||
        graphic_files == NULL || graphic_file_page == NULL || config == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (graphic_file_count == 0u) {
        *graphic_file_page = 0u;
    } else if (*graphic_file_page * FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE >= graphic_file_count) {
        *graphic_file_page = (graphic_file_count - 1u) / FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE;
    }

    dialog_entry_count = fractus_app_build_graphic_load_entries(
        dialog_entries,
        FRACTUS_APP_ARRAY_COUNT(dialog_entries),
        graphic_files,
        graphic_file_count,
        *graphic_file_page,
        &visible_file_count);
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    first_file = *graphic_file_page * FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE;

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_graphic_load(
            ui_framebuffer,
            fonts,
            "Cargar la paleta de un dibujo",
            "Seleccione un dibujo .drsg, .png o .bmp.",
            dialog_entries,
            dialog_entry_count,
            visible_file_count,
            fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones de botones. */
    if (fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == (int)visible_file_count + 1) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == (int)visible_file_count) {
            if (*graphic_file_page > 0u) {
                --(*graphic_file_page);
            }
        } else if (selected_menu == (int)visible_file_count + 2) {
            if (first_file + visible_file_count < graphic_file_count) {
                ++(*graphic_file_page);
            }
        } else if (selected_menu >= 0 && (size_t)selected_menu < visible_file_count) {
            if (fractus_app_load_graphic_palette_into_state(
                    graphic_files[first_file + (size_t)selected_menu].path,
                    drawing_framebuffer,
                    config,
                    cfg_path) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: loading palette from selected graphic failed");
            }

            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_change_graphic_palette_graphic_view(
    fractus_platform_context *platform,
    fractus_framebuffer *ui_framebuffer,
    fractus_framebuffer *drawing_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const fractus_app_graphic_file *graphic_files,
    size_t graphic_file_count,
    size_t *graphic_file_page,
    fractus_app_palette_file *palette_files,
    size_t *palette_file_count,
    size_t *palette_file_page,
    char *selected_graphic_path,
    size_t selected_graphic_path_size,
    fractus_config *config,
    const char *cfg_path,
    fractus_app_view *view)
{
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    size_t dialog_entry_count;
    size_t visible_file_count;
    size_t first_file;
    int selected_menu = -1;
    int cancelled = 0;

    if (platform == NULL || ui_framebuffer == NULL || drawing_framebuffer == NULL ||
        fonts == NULL || ui == NULL || graphic_files == NULL || palette_files == NULL ||
        graphic_file_page == NULL || palette_file_count == NULL || palette_file_page == NULL || selected_graphic_path == NULL || config == NULL ||
        view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (graphic_file_count == 0u) {
        *graphic_file_page = 0u;
    } else if (*graphic_file_page * FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE >= graphic_file_count) {
        *graphic_file_page = (graphic_file_count - 1u) / FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE;
    }

    dialog_entry_count = fractus_app_build_graphic_load_entries(
        dialog_entries,
        FRACTUS_APP_ARRAY_COUNT(dialog_entries),
        graphic_files,
        graphic_file_count,
        *graphic_file_page,
        &visible_file_count);
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    first_file = *graphic_file_page * FRACTUS_APP_GRAPHIC_FILE_PAGE_SIZE;

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_graphic_load(
            ui_framebuffer,
            fonts,
            "Cambiar la paleta de un dibujo",
            "Primero seleccione un .drsg, .png o .bmp.",
            dialog_entries,
            dialog_entry_count,
            visible_file_count,
            fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones de botones. */
    if (fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == (int)visible_file_count + 1) {
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == (int)visible_file_count) {
            if (*graphic_file_page > 0u) {
                --(*graphic_file_page);
            }
        } else if (selected_menu == (int)visible_file_count + 2) {
            if (first_file + visible_file_count < graphic_file_count) {
                ++(*graphic_file_page);
            }
        } else if (selected_menu >= 0 && (size_t)selected_menu < visible_file_count) {
            if (fractus_formats_copy_path(
                    graphic_files[first_file + (size_t)selected_menu].path,
                    selected_graphic_path,
                    selected_graphic_path_size) != FRACTUS_STATUS_OK ||
                fractus_app_load_graphic_into_state(
                    selected_graphic_path,
                    drawing_framebuffer,
                    config,
                    cfg_path) != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: loading graphic before palette change failed");
                selected_graphic_path[0] = '\0';
                *view = FRACTUS_APP_VIEW_MAIN_MENU;
            } else {
                *palette_file_count = fractus_app_list_palette_files(platform, palette_files, FRACTUS_APP_PALETTE_FILE_CAPACITY);
                *palette_file_page = 0u;
                *view = FRACTUS_APP_VIEW_CHANGE_GRAPHIC_PALETTE_PALETTE;
            }
        }
    }

    return FRACTUS_STATUS_OK;
}

fractus_status fractus_app_run_change_graphic_palette_palette_view(
    fractus_platform_context *platform,
    fractus_framebuffer *ui_framebuffer,
    fractus_framebuffer *drawing_framebuffer,
    const fractus_font_library *fonts,
    fractus_ui_context *ui,
    const fractus_app_palette_file *palette_files,
    size_t palette_file_count,
    size_t *palette_file_page,
    char *selected_graphic_path,
    fractus_config *config,
    const char *cfg_path,
    char *error_message,
    size_t error_message_size,
    fractus_graphic_metadata *loaded_metadata,
    int *has_loaded_metadata,
    fractus_app_view *view)
{
    fractus_app_menu_entry dialog_entries[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    fractus_ui_menu_option dialog_options[FRACTUS_APP_DIALOG_BUTTON_CAPACITY];
    size_t dialog_entry_count;
    size_t visible_file_count;
    size_t first_file;
    int selected_menu = -1;
    int cancelled = 0;

    if (platform == NULL || ui_framebuffer == NULL || drawing_framebuffer == NULL ||
        fonts == NULL || ui == NULL || palette_files == NULL || selected_graphic_path == NULL ||
        palette_file_page == NULL || config == NULL || error_message == NULL || view == NULL) {
        return FRACTUS_STATUS_INVALID_ARGUMENT;
    }

    if (palette_file_count == 0u) {
        *palette_file_page = 0u;
    } else if (*palette_file_page * FRACTUS_APP_PALETTE_FILE_PAGE_SIZE >= palette_file_count) {
        *palette_file_page = (palette_file_count - 1u) / FRACTUS_APP_PALETTE_FILE_PAGE_SIZE;
    }

    dialog_entry_count = fractus_app_build_palette_load_entries(
        dialog_entries,
        FRACTUS_APP_ARRAY_COUNT(dialog_entries),
        palette_files,
        palette_file_count,
        *palette_file_page,
        &visible_file_count);
    fractus_app_build_options_from_entries(dialog_options, dialog_entries, dialog_entry_count);
    first_file = *palette_file_page * FRACTUS_APP_PALETTE_FILE_PAGE_SIZE;

    /* 1. Contenedor exterior. */
    /* 2. Textos y controles. */
    if (fractus_app_render_palette_load(
            ui_framebuffer,
            fonts,
            "Cambiar la paleta de un dibujo",
            "Ahora seleccione la nueva paleta .drsp.",
            dialog_entries,
            dialog_entry_count,
            visible_file_count,
            fractus_ui_active_menu_index(ui, dialog_options, dialog_entry_count)) != FRACTUS_STATUS_OK) {
        return FRACTUS_STATUS_ERROR;
    }

    /* 3. Teclado. No hay campos editables directos en esta ventana. */

    /* 4. Raton y acciones de botones. */
    if (fractus_ui_menu(ui, dialog_options, dialog_entry_count, &selected_menu, &cancelled)) {
        if (cancelled || selected_menu == (int)visible_file_count + 1) {
            selected_graphic_path[0] = '\0';
            *view = FRACTUS_APP_VIEW_MAIN_MENU;
        } else if (selected_menu == (int)visible_file_count) {
            if (*palette_file_page > 0u) {
                --(*palette_file_page);
            }
        } else if (selected_menu == (int)visible_file_count + 2) {
            if (first_file + visible_file_count < palette_file_count) {
                ++(*palette_file_page);
            }
        } else if (selected_menu >= 0 && (size_t)selected_menu < visible_file_count) {
            fractus_status change_status = fractus_app_change_graphic_palette_into_state(
                platform,
                selected_graphic_path,
                palette_files[first_file + (size_t)selected_menu].path,
                drawing_framebuffer,
                config,
                cfg_path);
            if (change_status != FRACTUS_STATUS_OK) {
                fractus_app_log("runtime: changing selected graphic palette failed");
                if (change_status == FRACTUS_STATUS_UNSUPPORTED) {
                    (void)fractus_app_set_message(
                        error_message,
                        error_message_size,
                        "No hay nombres libres de fractus0001 a fractus9999.");
                    selected_graphic_path[0] = '\0';
                    *view = FRACTUS_APP_VIEW_ERROR;
                } else {
                    selected_graphic_path[0] = '\0';
                    *view = FRACTUS_APP_VIEW_MAIN_MENU;
                }
            } else {
                if (loaded_metadata != NULL && has_loaded_metadata != NULL) {
                    char json_path[512];
                    char *dot;
                    *has_loaded_metadata = 0;
                    if (fractus_formats_copy_path(selected_graphic_path, json_path, sizeof(json_path)) == FRACTUS_STATUS_OK) {
                        dot = strrchr(json_path, '.');
                        if (dot != NULL) {
                            (void)snprintf(dot, sizeof(json_path) - (size_t)(dot - json_path), ".json");
                        } else {
                            (void)strncat(json_path, ".json", sizeof(json_path) - strlen(json_path) - 1);
                        }
                        if (fractus_graphic_metadata_load_json(json_path, loaded_metadata) == FRACTUS_STATUS_OK) {
                            *has_loaded_metadata = 1;
                        }
                    }
                }
                selected_graphic_path[0] = '\0';
                *view = FRACTUS_APP_VIEW_GRAPHIC;
            }
        }
    }

    return FRACTUS_STATUS_OK;
}
