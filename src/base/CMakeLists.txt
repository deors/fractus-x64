add_library(fractus_base
    framebuffer.c
    palette.c
)
fractus_enable_warnings(fractus_base)
target_include_directories(fractus_base PUBLIC ${PROJECT_SOURCE_DIR}/src)

if(UNIX)
    target_link_libraries(fractus_base PUBLIC m)
endif()
