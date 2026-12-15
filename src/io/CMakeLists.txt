add_library(fractus_io
    indexed.c
    metadata.c
    paths.c
    png.c
    bmp.c
    drsg.c
    drsp.c
    config.c
    binary.c
)
fractus_enable_warnings(fractus_io)
target_link_libraries(fractus_io PUBLIC fractus_platform fractus_core)
