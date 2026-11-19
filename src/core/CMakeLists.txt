# the simulation itself, with no rendering or windowing
add_library(physio_core STATIC
    ArenaResource.cpp
    GlobalValues.cpp
    MemoryTracker.cpp
    Profiler.cpp
    ThreadPool.cpp
    TrackerOverrides.cpp
    UniformGrid.cpp
    World.cpp

    ArenaAllocator.h
    ArenaResource.h
    Definitions.h
    GlobalValues.h
    IVec3.h
    MemoryTracker.h
    Profiler.h
    ThreadPool.h
    TrackerMacros.h
    TrackerOverrides.h
    UniformGrid.h
    Vec3.h
    World.h
)

target_include_directories(physio_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# public because the core headers change depending on it
target_compile_definitions(physio_core PUBLIC
    $<$<CONFIG:Debug>:MEMORY_TRACKING>
)

target_link_libraries(physio_core PRIVATE physio_options)
