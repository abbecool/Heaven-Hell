cmake_minimum_required(VERSION 3.15)

set(MOTOR_STANDALONE OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(MOTOR_STANDALONE ON)
    project(motor VERSION 0.1 LANGUAGES CXX)
    include(CTest)
endif()

option(MOTOR_BUILD_TESTS "Build motor's standalone tests" ${MOTOR_STANDALONE})
option(MOTOR_BUILD_EXAMPLE "Build the motor minimal Game example" ${MOTOR_STANDALONE})

add_library(motor STATIC
    src/Collisions.cpp
    src/Physics.cpp
    src/Quadtree.cpp
    src/RandomArray.cpp
    src/SpriteDefinition.cpp
    src/Vec2.cpp
)
target_include_directories(motor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(motor PUBLIC cxx_std_20)

option(MOTOR_BUILD_AUDIO "Build SDL audio playback and resource support" ON)
if(MOTOR_BUILD_AUDIO)
    find_package(SDL3 CONFIG REQUIRED)
    find_package(SDL3_mixer CONFIG REQUIRED)
    target_sources(motor PRIVATE src/Audio.cpp)
    target_link_libraries(motor PRIVATE SDL3::SDL3 SDL3_mixer::SDL3_mixer)
endif()

option(MOTOR_BUILD_WINDOW "Build SDL window, input, and rendering support" ON)
if(MOTOR_BUILD_WINDOW)
    find_package(SDL3 3.4.0 CONFIG REQUIRED)
    find_package(SDL3_image CONFIG REQUIRED)
    find_package(SDL3_ttf CONFIG REQUIRED)

    set_source_files_properties(third_party/glad/src/glad.c PROPERTIES
        LANGUAGE CXX)

    target_sources(motor PRIVATE
        third_party/glad/src/glad.c
        src/Image.cpp
        src/Window.cpp
        src/SDLRenderBackend.cpp
        src/OpenGLGlyphAtlas.cpp
        src/OpenGLRenderBackend.cpp
        src/OpenGLSpriteBatch.cpp
    )
    target_link_libraries(motor PRIVATE
        SDL3::SDL3
        SDL3_image::SDL3_image
        SDL3_ttf::SDL3_ttf
    )
    target_include_directories(motor PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include)
endif()

if(MOTOR_BUILD_WINDOW AND MOTOR_BUILD_AUDIO)
    target_sources(motor PRIVATE src/Engine.cpp)
endif()

if(MOTOR_BUILD_TESTS)
    add_executable(motor_core_tests tests/test_core.cpp)
    target_link_libraries(motor_core_tests PRIVATE motor)
    add_test(NAME motor_core_tests COMMAND motor_core_tests)
endif()

if(MOTOR_BUILD_EXAMPLE)
    if(NOT MOTOR_BUILD_WINDOW OR NOT MOTOR_BUILD_AUDIO)
        message(FATAL_ERROR "motor_minimal_game requires MOTOR_BUILD_WINDOW and MOTOR_BUILD_AUDIO")
    endif()

    add_executable(motor_minimal_game examples/minimal_game.cpp)
    target_link_libraries(motor_minimal_game PRIVATE motor)
    add_custom_command(TARGET motor_minimal_game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/examples/assets"
            "$<TARGET_FILE_DIR:motor_minimal_game>/assets")
endif()
