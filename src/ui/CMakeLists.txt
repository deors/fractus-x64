add_library(fractus_ui
    font.c
    ui.c
    widgets.c
    numeric_field.c
    stepper.c
)
fractus_enable_warnings(fractus_ui)
target_link_libraries(fractus_ui PUBLIC fractus_platform)
