# headless benchmark so that the simulation can be run without the need for rendering
add_executable(physio_bench
    main.cpp
)

target_link_libraries(physio_bench PRIVATE physio_core physio_options)
