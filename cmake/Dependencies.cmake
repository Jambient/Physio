# third-party dependencies

include(FetchContent)

find_package(OpenGL REQUIRED)

# enkiTS task scheduler
set(ENKITS_BUILD_C_INTERFACE OFF)
set(ENKITS_BUILD_EXAMPLES OFF)

FetchContent_Declare(enkiTS
    URL https://github.com/dougbinks/enkiTS/archive/refs/tags/v1.12.tar.gz
    URL_HASH SHA256=8373b6199d56816bd3ba58432eae74e2ebd5afcfdffb723073cc34730b189fd5
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(enkiTS)

# glm maths, header only
set(GLM_BUILD_LIBRARY OFF)
set(GLM_BUILD_TESTS OFF)
set(GLM_BUILD_INSTALL OFF)

FetchContent_Declare(glm
    URL https://github.com/g-truc/glm/archive/refs/tags/1.0.3.tar.gz
    URL_HASH SHA256=6775e47231a446fd086d660ecc18bcd076531cfedd912fbd66e576b118607001
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(glm)
target_compile_definitions(glm INTERFACE GLM_FORCE_XYZW_ONLY)

# freeglut (TODO: replace later)
set(FREEGLUT_BUILD_SHARED_LIBS OFF)
set(FREEGLUT_BUILD_STATIC_LIBS ON)
set(FREEGLUT_BUILD_DEMOS OFF)

FetchContent_Declare(freeglut
    URL https://github.com/freeglut/freeglut/archive/refs/tags/v3.8.0.tar.gz
    URL_HASH SHA256=bc3d5ab1439769f53ce648657227d6f2f6de84d429cb1dbe0e98e0a2e61c4c49
    SYSTEM
    EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(freeglut)

# required to fix freeglut includes
add_library(glut INTERFACE)
target_include_directories(glut SYSTEM INTERFACE ${freeglut_SOURCE_DIR}/include)
target_compile_definitions(glut INTERFACE FREEGLUT_LIB_PRAGMAS=0)
target_link_libraries(glut INTERFACE freeglut_static OpenGL::GL OpenGL::GLU)

# no cmake on imgui so it is just downloaded and linked manually
FetchContent_Declare(imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v1.92.5.tar.gz
    URL_HASH SHA256=0eb50fe9aeba1a51f96b5843c7f630a32ed2e9362d693c61b87e4fa870cf826d
)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glut.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl2.cpp
)
target_include_directories(imgui SYSTEM PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC glut)
