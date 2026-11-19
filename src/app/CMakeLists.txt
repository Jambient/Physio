# windowed app that renders the simulation
add_executable(physio_app
    main.cpp
    Application.cpp
    Callbacks.cpp
    Camera.cpp
    InputManager.cpp

    Application.h
    Callbacks.h
    Camera.h
    InputManager.h
    Quaternion.h
)

target_link_libraries(physio_app PRIVATE physio_core imgui physio_options)

# run from the exe folder in visual studio, same as launching the exe directly
set_target_properties(physio_app PROPERTIES
    OUTPUT_NAME physio
    VS_DEBUGGER_WORKING_DIRECTORY $<TARGET_FILE_DIR:physio_app>
)
