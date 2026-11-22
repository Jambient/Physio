# the simulation itself, with no rendering or windowing
add_library(physio_core STATIC
    ImpulseCache.cpp
    MemoryTracker.cpp
    Profiler.cpp
    Scene.cpp
    TrackerOverrides.cpp
    UniformGrid.cpp
    World.cpp

    Contacts.h
    Definitions.h
    ImpulseCache.h
    IVec3.h
    MemoryTracker.h
    PhysicsConfig.h
    Profiler.h
    Scene.h
    TrackerMacros.h
    TrackerOverrides.h
    UniformGrid.h
    Vec3.h
    World.h
)

target_include_directories(physio_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(physio_core PUBLIC
    $<$<CONFIG:Debug>:MEMORY_TRACKING>
)
target_link_libraries(physio_core PUBLIC enkiTS)
target_link_libraries(physio_core PRIVATE physio_options)
