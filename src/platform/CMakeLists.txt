include(${PROJECT_SOURCE_DIR}/cmake/FractusSDL2.cmake)

fractus_resolve_sdl2(FRACTUS_SDL2_TARGET)

add_library(fractus_platform
    graphics.c
    platform.c
    video.c
    resources.c
    events.c
)
fractus_enable_warnings(fractus_platform)
target_link_libraries(fractus_platform PUBLIC fractus_base ${FRACTUS_SDL2_TARGET})
