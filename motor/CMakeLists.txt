add_library(motor STATIC
    src/RandomArray.cpp
    src/SpriteDefinition.cpp
    src/Vec2.cpp
)
target_include_directories(motor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(motor PUBLIC cxx_std_20)
