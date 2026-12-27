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

option(MOTOR_BUILD_WINDOW "Build window and input support" ON)
if(MOTOR_BUILD_WINDOW)
    find_package(SDL3 CONFIG REQUIRED)
    target_sources(motor PRIVATE src/Window.cpp)
    target_link_libraries(motor PRIVATE SDL3::SDL3)
endif()
