cmake_minimum_required(VERSION 3.30)
project(nab2Dlib LANGUAGES CXX)

# Use the SDL targets of the parent project if it already added them (e.g. as
# submodules), otherwise look for an installed SDL.
if(NOT TARGET SDL3::SDL3)
    find_package(SDL3 REQUIRED CONFIG)
endif()
if(NOT TARGET SDL3_ttf::SDL3_ttf)
    find_package(SDL3_ttf REQUIRED CONFIG)
endif()
if(NOT TARGET SDL3_image::SDL3_image)
    find_package(SDL3_image REQUIRED CONFIG)
endif()

add_library(gfx STATIC
    src/texture.cpp
    src/text.cpp
    src/shapes.cpp
    src/object_base.cpp)

target_compile_features(gfx PUBLIC cxx_std_23)

target_include_directories(gfx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(gfx
    PUBLIC SDL3::SDL3 SDL3_ttf::SDL3_ttf
    PRIVATE SDL3_image::SDL3_image)
