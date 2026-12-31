cmake_minimum_required(VERSION 3.20)

project(opengl_helper_classes VERSION 1.0.0 LANGUAGES C CXX)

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

find_package(glfw3 QUIET)
find_package(OpenGL REQUIRED)

if(glfw3_FOUND)
    target_link_libraries(oph PUBLIC glfw OpenGL::GL ${CMAKE_DL_LIBS})
elseif(MSVC AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lib/glfw3.lib")
    target_link_libraries(oph PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lib/glfw3.lib"
        opengl32
        ${CMAKE_DL_LIBS}
    )
else()
    message(FATAL_ERROR "GLFW not found; install glfw3 (e.g. mingw-w64-ucrt-x86_64-glfw in MSYS2 UCRT64)")
endif()

if(WIN32)
    target_link_libraries(oph PUBLIC gdi32 user32 shell32)
endif()

if(MSVC)
    target_compile_options(oph PRIVATE /W4)
endif()


