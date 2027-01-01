add_library(fractus_core
    plane.c
    precision.c
    mandelbrot.c
    julia.c
    julia_animation.c
    biomorphs.c
    plasma.c
    attractors.c
    curves.c
    mountains.c
    honda.c
    newton.c
    ferns.c
)
fractus_enable_warnings(fractus_core)
target_link_libraries(fractus_core PUBLIC fractus_base)

find_package(OpenMP)
if(OpenMP_C_FOUND)
    target_link_libraries(fractus_core PUBLIC OpenMP::OpenMP_C)
endif()
