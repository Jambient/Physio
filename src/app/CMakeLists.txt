# windowed app that renders the simulation
add_executable(physio_app
    main.cpp
    AppOptions.cpp
    Application.cpp
    ApplicationUI.cpp
    BoundsHandles.cpp
    Callbacks.cpp
    Camera.cpp
    Renderer.cpp
    Shader.cpp

    AppOptions.h
    Application.h
    BoundsHandles.h
    Callbacks.h
    Camera.h
    Renderer.h
    Shader.h
)

target_link_libraries(physio_app PRIVATE physio_core imgui glad physio_options)

# run from the exe folder in visual studio, same as launching the exe directly
set_target_properties(physio_app PROPERTIES
    OUTPUT_NAME physio
    VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:physio_app>
)

# copy the shaders next to the exe whenever one changes, they are loaded at runtime
set(shaderSources
    shaders/sphere.vert
    shaders/sphere.frag
    shaders/wall.vert
    shaders/wall.frag
)

set(shaderOutputs)
foreach(shader IN LISTS shaderSources)
    set(output ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/$<CONFIG>/${shader})
    add_custom_command(OUTPUT ${output}
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/${shader} ${output}
        DEPENDS ${shader}
        COMMENT "Copying ${shader}"
    )
    list(APPEND shaderOutputs ${output})
endforeach()

add_custom_target(physio_shaders DEPENDS ${shaderOutputs} SOURCES ${shaderSources})
add_dependencies(physio_app physio_shaders)
