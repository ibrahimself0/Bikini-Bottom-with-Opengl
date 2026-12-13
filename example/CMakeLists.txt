add_executable(oph_example main.cpp)
target_link_libraries(oph_example PRIVATE oph::oph)
target_compile_features(oph_example PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(oph_example PRIVATE /W4)
endif()

add_custom_command(TARGET oph_example POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:oph_example>/shaders"
    COMMENT "Copying example shaders next to the executable"
)

set_target_properties(oph_example PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:oph_example>"
)
