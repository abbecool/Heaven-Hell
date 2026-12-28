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
    find_package(SDL3 CONFIG REQUIRED)
    find_package(SDL3_image CONFIG REQUIRED)
    find_package(SDL3_ttf CONFIG REQUIRED)

    set_source_files_properties(third_party/glad/src/glad.c PROPERTIES
        LANGUAGE CXX)
    add_library(motor_glad STATIC third_party/glad/src/glad.c)
    target_include_directories(motor_glad PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include)

    target_sources(motor PRIVATE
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
        motor_glad
    )
    target_include_directories(motor PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/glad/include)
endif()

if(MOTOR_BUILD_WINDOW AND MOTOR_BUILD_AUDIO)
    target_sources(motor PRIVATE src/Engine.cpp)
endif()
