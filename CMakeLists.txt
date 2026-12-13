cmake_minimum_required(VERSION 3.20)

project(opengl_helper_classes VERSION 1.0.0 LANGUAGES C CXX)

option(OPH_BUILD_EXAMPLE "Build the example program" ON)
option(OPH_BUNDLE_GLAD "Compile the bundled glad loader into oph" ON)

add_library(oph STATIC
    include/oph/Camera.h
    include/oph/Controls.h
    include/oph/EBO.h
    include/oph/Mesh.h
    include/oph/Shader.h
    include/oph/SmoothValue.h
    include/oph/VAO.h
    include/oph/VBO.h
    include/oph/Vertex.h

    src/Camera.cpp
    src/Controls.cpp
    src/EBO.cpp
    src/Mesh.cpp
    src/Shader.cpp
    src/SmoothValue.cpp
    src/VAO.cpp
    src/VBO.cpp
)
add_library(oph::oph ALIAS oph)

target_compile_features(oph PUBLIC cxx_std_17)
target_include_directories(oph PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/include"
)
# GLFW must not include the system GL headers; glad owns the GL declarations.
target_compile_definitions(oph PUBLIC GLFW_INCLUDE_NONE)

if(OPH_BUNDLE_GLAD)
    target_sources(oph PRIVATE third_party/glad.c)
endif()

if(WIN32)
    target_link_libraries(oph PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lib/glfw3.lib"
        opengl32
        gdi32
        user32
        shell32
    )
else()
    find_package(glfw3 REQUIRED)
    find_package(OpenGL REQUIRED)
    target_link_libraries(oph PUBLIC glfw OpenGL::GL ${CMAKE_DL_LIBS})
endif()

if(MSVC)
    target_compile_options(oph PRIVATE /W4)
endif()

if(OPH_BUILD_EXAMPLE)
    add_subdirectory(example)
    set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT oph_example)
endif()
