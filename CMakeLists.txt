cmake_minimum_required(VERSION 3.28)

project(Physio
    DESCRIPTION "Optimised multithreaded sphere physics simulation"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# debug and release builds
set(CMAKE_CONFIGURATION_TYPES Debug Release CACHE STRING "" FORCE)

# also include .pdb in release
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,Release>:ProgramDatabase>")

# whole program optimisation for every target in release
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)

# put every executable in build/bin/<config>
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(cmake/Dependencies.cmake)

# compiler and linker settings shared by all physio targets
add_library(physio_options INTERFACE)

target_compile_options(physio_options INTERFACE
    /W3
    /sdl
    /permissive-
    $<$<CONFIG:Release>:/Gy /Oi>
)

target_link_options(physio_options INTERFACE
    $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF>
)

add_subdirectory(src/core)
add_subdirectory(src/app)
add_subdirectory(src/bench)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT physio_app)
