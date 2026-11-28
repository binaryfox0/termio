cmake_minimum_required(VERSION 3.10)

project(termio LANGUAGES C)

option(TERMIO_BUILD_WITH_ASAN "Build termio with AddressSanitizer" OFF)
option(TERMIO_BUILD_EXAMPLES "Build termio's examples" OFF)
# option(TERMIO_LOG_STDOUT "Write termio log messages to stdout" OFF)

function(target_add_asan target_name)
    if(NOT TERMIO_BUILD_WITH_ASAN)
        return()
    endif()

    if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR
            "AddressSanitizer is not supported by '${CMAKE_C_COMPILER_ID}'")
    endif()

    target_compile_options(${target_name} PRIVATE
        $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:
            -fsanitize=address,leak
            -fno-omit-frame-pointer
        >
    )

    target_link_options(${target_name} PRIVATE
        $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:
            -fsanitize=address,leak
        >
    )
endfunction()

function(target_add_strict_flags target_name)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        return()
    endif()

    target_compile_options(${target_name} PRIVATE
        $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:
            -Werror
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wcast-align
            -Wcast-qual
            -Wwrite-strings
            -Wstrict-prototypes
            -Wmissing-prototypes
            -Wshadow
            -Wswitch
            -Wundef
            -Wnull-dereference
            -Wformat=2
            -fdiagnostics-show-option
            -Winit-self
            -Wmissing-include-dirs
            -Wdisabled-optimization
            -Wno-unused-parameter
            -Wno-parentheses
        >
    )
endfunction()

add_library(termio STATIC 
    src/termio_alloc.c
    src/termio_texture.c
    src/termio_renderer.c)

target_include_directories(termio PUBLIC include)
set_target_properties(termio PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO)

target_add_asan(termio)
target_add_strict_flags(termio)

if(TERMIO_BUILD_EXAMPLES)
    add_subdirectory(example)
endif()
