set(TEST_TARGETS
    test_biomorphs
    test_fractals
)
if(NOT FRACTUS_CORE_ONLY)
    list(APPEND TEST_TARGETS test_formats test_font test_graphic_palette test_animation_config test_julia_playback test_attractors_config test_curves_config test_mountains test_ferns test_honda test_stepper)
endif()

foreach(test_name ${TEST_TARGETS})
    add_executable(${test_name}
        ${test_name}.c
    )

    target_include_directories(${test_name} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${PROJECT_SOURCE_DIR}/src
    )

    target_link_libraries(${test_name} PRIVATE
        fractus_core
    )

    if(test_name STREQUAL "test_ferns" OR test_name STREQUAL "test_honda" OR test_name STREQUAL "test_mountains" OR test_name STREQUAL "test_curves_config" OR test_name STREQUAL "test_attractors_config" OR test_name STREQUAL "test_animation_config" OR test_name STREQUAL "test_julia_playback")
        target_link_libraries(${test_name} PRIVATE fractus_app)
        target_compile_definitions(${test_name} PRIVATE FRACTUS_FONT_PATH="${PROJECT_SOURCE_DIR}/fractus.fon")
    elseif(test_name STREQUAL "test_graphic_palette")
        target_link_libraries(test_graphic_palette PRIVATE fractus_app)
    elseif(test_name STREQUAL "test_formats")
        target_link_libraries(test_formats PRIVATE fractus_io)
    elseif(test_name STREQUAL "test_stepper")
        target_link_libraries(test_stepper PRIVATE fractus_ui)
        target_compile_definitions(test_stepper PRIVATE FRACTUS_FONT_PATH="${PROJECT_SOURCE_DIR}/fractus.fon")
    elseif(test_name STREQUAL "test_font")
        target_link_libraries(test_font PRIVATE fractus_ui)
    endif()

    if(MSVC)
        target_compile_options(${test_name} PRIVATE /W4)
    else()
        target_compile_options(${test_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
