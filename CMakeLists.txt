cmake_minimum_required(VERSION 3.28)

project(Physio
    DESCRIPTION "Optimised multithreaded sphere physics simulation"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# debug and release builds
set(CMAKE_CONFIGURATION_TYPES Debug Release CACHE STRING "" FORCE)

# also include .pdb in release
set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,Release>:ProgramDatabase>")

include(cmake/Dependencies.cmake)

# set up the main application
set(PHYSIO_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/physio/Physio)

set(PHYSIO_SOURCES
    ${PHYSIO_SOURCE_DIR}/main.cpp
    ${PHYSIO_SOURCE_DIR}/Application.cpp
    ${PHYSIO_SOURCE_DIR}/ArenaResource.cpp
    ${PHYSIO_SOURCE_DIR}/Callbacks.cpp
    ${PHYSIO_SOURCE_DIR}/Camera.cpp
    ${PHYSIO_SOURCE_DIR}/GlobalValues.cpp
    ${PHYSIO_SOURCE_DIR}/InputManager.cpp
    ${PHYSIO_SOURCE_DIR}/MemoryTracker.cpp
    ${PHYSIO_SOURCE_DIR}/Profiler.cpp
    ${PHYSIO_SOURCE_DIR}/ThreadPool.cpp
    ${PHYSIO_SOURCE_DIR}/TrackerOverrides.cpp
    ${PHYSIO_SOURCE_DIR}/UniformGrid.cpp
    ${PHYSIO_SOURCE_DIR}/World.cpp
)

set(PHYSIO_HEADERS
    ${PHYSIO_SOURCE_DIR}/Application.h
    ${PHYSIO_SOURCE_DIR}/ArenaAllocator.h
    ${PHYSIO_SOURCE_DIR}/ArenaResource.h
    ${PHYSIO_SOURCE_DIR}/Callbacks.h
    ${PHYSIO_SOURCE_DIR}/Camera.h
    ${PHYSIO_SOURCE_DIR}/Definitions.h
    ${PHYSIO_SOURCE_DIR}/GlobalValues.h
    ${PHYSIO_SOURCE_DIR}/InputManager.h
    ${PHYSIO_SOURCE_DIR}/IVec3.h
    ${PHYSIO_SOURCE_DIR}/MemoryTracker.h
    ${PHYSIO_SOURCE_DIR}/Profiler.h
    ${PHYSIO_SOURCE_DIR}/Quaternion.h
    ${PHYSIO_SOURCE_DIR}/ThreadPool.h
    ${PHYSIO_SOURCE_DIR}/TrackerMacros.h
    ${PHYSIO_SOURCE_DIR}/TrackerOverrides.h
    ${PHYSIO_SOURCE_DIR}/UniformGrid.h
    ${PHYSIO_SOURCE_DIR}/Vec3.h
    ${PHYSIO_SOURCE_DIR}/World.h
)

add_executable(physio ${PHYSIO_SOURCES} ${PHYSIO_HEADERS})
source_group(TREE ${PHYSIO_SOURCE_DIR} FILES ${PHYSIO_SOURCES} ${PHYSIO_HEADERS})

target_link_libraries(physio PRIVATE imgui)

target_compile_definitions(physio PRIVATE
    $<$<CONFIG:Debug>:MEMORY_TRACKING>
)

target_compile_options(physio PRIVATE
    /W3
    /sdl
    /permissive-
    $<$<CONFIG:Release>:/Gy /Oi>
)

target_link_options(physio PRIVATE
    $<$<CONFIG:Release>:/DEBUG /OPT:REF /OPT:ICF>
)

set_target_properties(physio imgui PROPERTIES
    INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
)

# run from source folder
set_target_properties(physio PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY ${PHYSIO_SOURCE_DIR}
)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT physio)
