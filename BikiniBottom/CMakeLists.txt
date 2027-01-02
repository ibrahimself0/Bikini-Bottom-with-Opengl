cmake_minimum_required(VERSION 3.20)

project(BikiniBottom VERSION 0.1.0 LANGUAGES C CXX)

# The helper library is the parent folder in this layout; keep a fallback for
# the older layout where BikiniBottom and opengl-helper-classes were siblings.
get_filename_component(OPH_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
if(NOT EXISTS "${OPH_ROOT}/CMakeLists.txt")
    set(OPH_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../opengl-helper-classes")
endif()
add_subdirectory("${OPH_ROOT}" "${CMAKE_CURRENT_BINARY_DIR}/oph_build")

set(BB_SOURCES
    main.cpp
    src/Geometry.cpp
    src/Texture.cpp
    src/TextureManager.cpp
    src/Collider.cpp
    src/CollisionWorld.cpp
    src/Terrain.cpp
    src/LightSystem.cpp
    src/WaterAtmosphere.cpp
    src/Material.cpp
    src/SceneObject.cpp
    src/Renderer.cpp
    src/Physics.cpp
    src/CameraRig.cpp
    src/InputManager.cpp
    src/Roads.cpp
    src/DiverTree.cpp
    src/Zone1Residential.cpp
    src/Zone2KrustyKrab.cpp
    src/Zone3ReefPark.cpp
    src/Zone4Harbor.cpp
    src/LaunchPad.cpp
    src/World.cpp
    src/Application.cpp
    src/HouseBuilders.cpp
    src/HousePineapple.cpp
    src/HouseTiki.cpp
    src/HouseRock.cpp
    src/HouseStone.cpp
    src/RockLine.cpp
    src/ParkBuilders.cpp
)

set(BB_HEADERS
    include/bb/Config.h
    include/bb/MathUtils.h
    include/bb/Geometry.h
    include/bb/Texture.h
    include/bb/TextureManager.h
    include/bb/Material.h
    include/bb/SceneObject.h
    include/bb/Collider.h
    include/bb/CollisionWorld.h
    include/bb/Terrain.h
    include/bb/LightSystem.h
    include/bb/WaterAtmosphere.h
    include/bb/Renderer.h
    include/bb/Physics.h
    include/bb/CameraRig.h
    include/bb/InputManager.h
    include/bb/Roads.h
    include/bb/Zone1Residential.h
    include/bb/Zone2KrustyKrab.h
    include/bb/Zone3ReefPark.h
    include/bb/Zone4Harbor.h
    include/bb/LaunchPad.h
    include/bb/World.h
    include/bb/Application.h

)

add_executable(BikiniBottom ${BB_SOURCES} ${BB_HEADERS})
target_include_directories(BikiniBottom PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(BikiniBottom PRIVATE oph::oph)
target_compile_features(BikiniBottom PRIVATE cxx_std_17)

find_package(ZLIB QUIET)
if(ZLIB_FOUND)
    target_link_libraries(BikiniBottom PRIVATE ZLIB::ZLIB)
    target_compile_definitions(BikiniBottom PRIVATE BB_HAS_ZLIB=1)
endif()

if(MSVC)
    target_compile_options(BikiniBottom PRIVATE /W4)
else()
    target_compile_options(BikiniBottom PRIVATE -Wall -Wextra)
endif()

# Shaders and generated textures are loaded relative to the executable.
add_custom_command(TARGET BikiniBottom POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:BikiniBottom>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:BikiniBottom>/assets"
    COMMENT "Copying BikiniBottom shaders and assets next to the executable"
)

set_target_properties(BikiniBottom PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:BikiniBottom>"
)
