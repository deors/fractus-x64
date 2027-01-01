add_library(fractus_app STATIC
    buffers.c
    app.c
    dispatch.c
    draw_mandelbrot.c
    draw_julia.c
    draw_biomorphs.c
    draw_plasma.c
    draw_attractors.c
    attractor_view.c
    draw_graphic.c
    palette_editor.c
    file_browser.c
    display.c
    zoom.c
    hud.c
    render.c
    palette_flow.c
    dialogs.c
    navigation.c
    commons.c
    files.c
    config.c
    animation_config.c
    mandelbrot.c
    julia.c
    julia_playback.c
    biomorphs.c
    plasma.c
    attractors.c
    curves.c
    mountains.c
    honda.c
    newton.c
    ferns.c
)
fractus_enable_warnings(fractus_app)
target_link_libraries(fractus_app PUBLIC fractus_io fractus_ui)

add_executable(fractus_x64 WIN32 main.c)
fractus_enable_warnings(fractus_x64)
target_link_libraries(fractus_x64 PRIVATE fractus_app)

if(MSVC)
    # The WINDOWS subsystem still enters through main(). SDL_MAIN_HANDLED
    # is set in the platform code, so there is no WinMain.
    target_link_options(fractus_x64 PRIVATE "/ENTRY:mainCRTStartup")
endif()

if(WIN32)
    find_program(FRACTUS_FFMPEG ffmpeg HINTS "${PROJECT_SOURCE_DIR}/build/ffmpeg-portable/bin")
    if(FRACTUS_FFMPEG)
        add_custom_command(TARGET fractus_x64 POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${FRACTUS_FFMPEG}" "$<TARGET_FILE_DIR:fractus_x64>/ffmpeg.exe")
    endif()
endif()

if(MINGW)
    get_filename_component(MINGW_BIN_DIR ${CMAKE_C_COMPILER} DIRECTORY)
    set(_fractus_runtime_dlls
        "${MINGW_BIN_DIR}/libgomp-1.dll"
        "${MINGW_BIN_DIR}/libwinpthread-1.dll"
        "${MINGW_BIN_DIR}/libgcc_s_seh-1.dll"
    )
    if(EXISTS "${MINGW_BIN_DIR}/SDL2.dll")
        list(APPEND _fractus_runtime_dlls "${MINGW_BIN_DIR}/SDL2.dll")
    endif()
    add_custom_command(TARGET fractus_x64 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${_fractus_runtime_dlls}
            $<TARGET_FILE_DIR:fractus_x64>
    )
endif()
