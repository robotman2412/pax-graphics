# SPDX-License-Identifier: MIT

cmake_minimum_required(VERSION 3.13)
project(pax_graphics_tests LANGUAGES C CXX)

enable_testing()
set(CMAKE_EXPORT_COMPILE_COMMANDS true)
add_compile_options("$<$<CONFIG:Debug>:-Og>")

option(PAX_TEST_ASAN "Use AddressSanitizer to catch reads and writes into framebuffer guards" OFF)
if(PAX_TEST_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
    add_compile_definitions(PAX_TEST_ASAN)
endif()

set(PAX_STATIC ON)
set(PAX_NO_GUI ON)
add_subdirectory(.. pax-graphics)

set(PAX_TEST_ARGS "" CACHE STRING "Framebuffer arguments passed to every test")
separate_arguments(framebuffer_args NATIVE_COMMAND "${PAX_TEST_ARGS}")

option(PAX_TEST_ORIENTATIONS "Run tests in every framebuffer orientation" OFF)
set(PAX_TEST_FORMATS "" CACHE STRING "Pixel format sweep (bpp or all)")

set(orientations default)
if(PAX_TEST_ORIENTATIONS)
    set(orientations UPRIGHT ROT_CCW ROT_HALF ROT_CW FLIP_H ROT_CCW_FLIP_H ROT_HALF_FLIP_H ROT_CW_FLIP_H)
endif()

set(formats default)
if(PAX_TEST_FORMATS STREQUAL "bpp")
    set(formats 1_GREY 2_GREY 4_1111ARGB 8_332RGB 16_565RGB 24_888RGB 32_8888ARGB)
elseif(PAX_TEST_FORMATS STREQUAL "all")
    set(format_header "${CMAKE_CURRENT_SOURCE_DIR}/../core/include/helpers/pax_buf_type.inc")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${format_header}")
    file(STRINGS "${format_header}" format_definitions REGEX "^PAX_DEF_BUF_TYPE_")
    set(formats)
    foreach(definition IN LISTS format_definitions)
        string(REGEX REPLACE "^.*PAX_BUF_([A-Z0-9_]+)\\)$" "\\1" format "${definition}")
        list(APPEND formats "${format}")
    endforeach()
elseif(PAX_TEST_FORMATS)
    message(FATAL_ERROR "PAX_TEST_FORMATS must be empty, bpp, or all")
endif()

add_library(test_harness STATIC 
    harness/testcase.c
)
target_include_directories(test_harness PUBLIC harness)
target_link_libraries(test_harness PUBLIC pax_gfx)

set(test_cases
    clip/clamping
    clip/mark_dirty
    clip/prim_overdraw
    clip/text_overdraw
    clip/text_underdraw
    dirty/fuzzer
    dirty/text
    rendering/rect_sampling
    rendering/quad_sampling
)

foreach(test_path IN ITEMS ${test_cases})
    string(REPLACE / - test_target ${test_path})
    add_executable(${test_target} ${test_path}.c)
    target_link_libraries(${test_target} PRIVATE test_harness)
    set_target_properties(${test_target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}"
    )
    foreach(orientation IN LISTS orientations)
        foreach(format IN LISTS formats)
            set(test_name "${test_target}")
            set(test_args ${framebuffer_args})
            if(NOT orientation STREQUAL "default")
                string(APPEND test_name ".${orientation}")
                list(APPEND test_args --orientation "PAX_O_${orientation}")
            endif()
            if(NOT format STREQUAL "default")
                string(APPEND test_name ".${format}")
                list(APPEND test_args --pixfmt "PAX_BUF_${format}")
            endif()
            add_test(NAME "${test_name}" COMMAND ${test_target} ${test_args})
            set_tests_properties("${test_name}" PROPERTIES SKIP_RETURN_CODE 99)
        endforeach()
    endforeach()
endforeach()

# A one-pixel span has no interval between samples for UV interpolation.
add_test(NAME rect-single-pixel COMMAND rect-sampling --single-pixel ${framebuffer_args})
set_tests_properties(rect-single-pixel PROPERTIES SKIP_RETURN_CODE 99)

function(add_fixpt_test name fixed long_fixed bits)
    add_executable(${name} arith/fixpt.c)
    target_include_directories(${name} PRIVATE ../core/include)
    target_compile_definitions(${name} PRIVATE
        CONFIG_PAX_USE_FIXED_POINT=${fixed}
        CONFIG_PAX_USE_LONG_FIXED_POINT=${long_fixed}
        EXPECTED_BITS=${bits}
    )
    target_link_libraries(${name} PRIVATE m)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_fixpt_test(fixpt-32 1 0 32)
add_fixpt_test(fixpt-64 1 1 64)
add_fixpt_test(fixpt-float32 0 0 32)
