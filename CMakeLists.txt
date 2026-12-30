cmake_minimum_required(VERSION 3.30)
project(nab2Dlib LANGUAGES CXX)

# SDL comes from the submodules in vendored/, unless the parent project already
# added its own copy. SYSTEM keeps warning flags from firing on SDL's headers.
if(NOT TARGET SDL3::SDL3)
    add_subdirectory(vendored/SDL EXCLUDE_FROM_ALL SYSTEM)
endif()
if(NOT TARGET SDL3_image::SDL3_image)
    add_subdirectory(vendored/SDL3_Image EXCLUDE_FROM_ALL SYSTEM)
endif()
if(NOT TARGET SDL3_ttf::SDL3_ttf)
    add_subdirectory(vendored/SDL_ttf EXCLUDE_FROM_ALL SYSTEM)
endif()

add_library(nab2D STATIC
    src/texture.cpp
    src/text.cpp
    src/shapes.cpp
    src/object_base.cpp
    src/collidable_base.cpp
    src/collision_manager.cpp)

target_compile_features(nab2D PUBLIC cxx_std_23)

target_include_directories(nab2D PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(nab2D
    PUBLIC SDL3::SDL3 SDL3_ttf::SDL3_ttf
    PRIVATE SDL3_image::SDL3_image)
