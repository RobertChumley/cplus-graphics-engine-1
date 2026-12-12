cmake_minimum_required(VERSION 4.3)

project(OpenGLEngine LANGUAGES C CXX)


set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui)


find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(Freetype REQUIRED)

add_library(glad STATIC
    external/glad/src/gl.c
)
target_include_directories(glad PUBLIC
        external/glad/include
)

add_library(imgui STATIC
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_demo.cpp

        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
)


add_executable(engine
    src/main.cpp
        include/font_loader.hpp
        include/gui_context.hpp
)

target_link_libraries(engine PRIVATE
        glad
        glfw
        OpenGL::GL
        glm::glm
        Freetype::Freetype
        imgui
    ${CMAKE_DL_LIBS}
)

file(COPY shaders/mesh.frag shaders/mesh.vert
    DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/shaders
)