cmake_minimum_required(VERSION 3.16)

include(ExternalProject)

find_program(MESON_EXECUTABLE meson REQUIRED)

set(FATMAP_SOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/_deps/fatmap-src")
set(FATMAP_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/_deps/fatmap-build")
set(FATMAP_INSTALL_DIR "${CMAKE_CURRENT_BINARY_DIR}/_deps/fatmap-install")
set(FATMAP_LIBRARY "${FATMAP_INSTALL_DIR}/lib/libfatmap.a")

# Forward CMake compiler configuration to Meson.
set(FATMAP_NATIVE_FILE "${CMAKE_CURRENT_BINARY_DIR}/fatmap-native.ini")

file(WRITE "${FATMAP_NATIVE_FILE}"
    "[binaries]\n"
    "c = '${CMAKE_C_COMPILER}'\n"
)

# Forward compiler arguments and flags.
set(FATMAP_C_ARGS "")

if(CMAKE_C_COMPILER_ARG1)
    separate_arguments(FATMAP_COMPILER_ARG1 NATIVE_COMMAND
        "${CMAKE_C_COMPILER_ARG1}")
    list(APPEND FATMAP_C_ARGS ${FATMAP_COMPILER_ARG1})
endif()

if(CMAKE_C_FLAGS)
    separate_arguments(FATMAP_C_FLAGS NATIVE_COMMAND
        "${CMAKE_C_FLAGS}")
    list(APPEND FATMAP_C_ARGS ${FATMAP_C_FLAGS})
endif()

# Escape arguments for Meson array syntax.
set(FATMAP_MESON_C_ARGS "")
foreach(flag IN LISTS FATMAP_C_ARGS)
    string(REPLACE "\\" "\\\\" flag "${flag}")
    string(REPLACE "'" "\\'" flag "${flag}")
    list(APPEND FATMAP_MESON_C_ARGS "'${flag}'")
endforeach()

if(FATMAP_MESON_C_ARGS)
    list(JOIN FATMAP_MESON_C_ARGS ", " FATMAP_MESON_C_ARGS_STRING)

    file(APPEND "${FATMAP_NATIVE_FILE}"
        "\n[built-in options]\n"
        "c_args = [${FATMAP_MESON_C_ARGS_STRING}]\n"
    )
endif()

# Fetch and build FatMap.
ExternalProject_Add(fatmap_external
    GIT_REPOSITORY https://github.com/xls/fatmap.git
    GIT_TAG v0.12.0
    GIT_SHALLOW TRUE

    SOURCE_DIR "${FATMAP_SOURCE_DIR}"
    BINARY_DIR "${FATMAP_BUILD_DIR}"

    CONFIGURE_COMMAND
        "${MESON_EXECUTABLE}" setup
        --native-file "${FATMAP_NATIVE_FILE}"
        --backend=ninja
        --prefix=${FATMAP_INSTALL_DIR}
        --libdir=lib
        --default-library=static
        --buildtype=plain
        -Dsandbox=disabled
        -Dtests=false
        -Dprofile=false
        <BINARY_DIR> <SOURCE_DIR>

    BUILD_COMMAND
        "${MESON_EXECUTABLE}" compile -C <BINARY_DIR>

    INSTALL_COMMAND
        "${MESON_EXECUTABLE}" install -C <BINARY_DIR>

    BUILD_BYPRODUCTS
        "${FATMAP_LIBRARY}"
)

# Imported FatMap target.
file(MAKE_DIRECTORY "${FATMAP_INSTALL_DIR}/include")

add_library(fatmap STATIC IMPORTED GLOBAL)

set_target_properties(fatmap PROPERTIES
    IMPORTED_LOCATION "${FATMAP_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${FATMAP_INSTALL_DIR}/include"
    INTERFACE_COMPILE_DEFINITIONS FM_PROFILE=0)

if(UNIX)
    find_package(Threads REQUIRED)
    target_link_libraries(fatmap INTERFACE Threads::Threads m)
endif()

if(TERMIO_BUILD_WITH_ASAN)
    set(APARSE_BUILD_WITH_ASAN BOOL "" FORCE TRUE)
endif()
add_subdirectory(deps/aparse)

# Cube example.
add_executable(cube font.c cube.c common.c)
add_dependencies(cube fatmap_external)
target_link_libraries(cube PRIVATE termio fatmap aparse)
target_add_asan(cube)

add_executable(input input.c)
target_link_libraries(input PRIVATE termio aparse)
target_add_asan(input)

add_executable(clipping clipping.c common.c)
target_link_libraries(clipping PRIVATE termio aparse)
target_add_asan(clipping)

add_executable(cursor cursor.c common.c)
target_link_libraries(cursor PRIVATE termio aparse)
target_add_asan(cursor)