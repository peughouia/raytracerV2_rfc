cmake_minimum_required(VERSION 3.20)

project(Raytracer
    VERSION 0.1.0
    DESCRIPTION "A modern C++ raytracer project for educational animation rendering"
    LANGUAGES CXX
)

# Enforce Modern C++20 Standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for IDEs (clangd, Zed, VS Code)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Configure common warning flags for our targets (keeps external dependencies like Catch2 clean)
add_library(project_warnings INTERFACE)
if(MSVC)
    target_compile_options(project_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(project_warnings INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# ==============================================================================
# External Dependencies
# ==============================================================================
include(FetchContent)

# LodePNG: PNG encoder/decoder without external dependencies
FetchContent_Declare(
    lodepng
    GIT_REPOSITORY https://github.com/lvandeve/lodepng.git
    GIT_TAG        7b2893e35891c0c85bee5595caafaf3c2044b409
)
FetchContent_MakeAvailable(lodepng)

add_library(lodepng STATIC
    ${lodepng_SOURCE_DIR}/lodepng.cpp
    ${lodepng_SOURCE_DIR}/lodepng.h
)
target_include_directories(lodepng SYSTEM PUBLIC
    ${lodepng_SOURCE_DIR}
)

# stb: single-header JPEG writer (stb_image_write.h) and reader for tests (stb_image.h)
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        6b5799bae8a1fe3792691ef4b72ae26434c3e799
)
FetchContent_MakeAvailable(stb)

add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE
    ${stb_SOURCE_DIR}
)

# nlohmann/json: reads scene files (see docs/adr/0012-read-scene-files-nlohmann-json.md)
FetchContent_Declare(
    nlohmann_json
    URL      https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

add_library(json_headers INTERFACE)
target_include_directories(json_headers SYSTEM INTERFACE
    ${nlohmann_json_SOURCE_DIR}/include
)

# ==============================================================================
# Raytracer Core Library
# ==============================================================================
# All modular raytracing logic (math, rays, cameras, objects) goes here.
# This makes unit testing straightforward and decoupled from main().
add_library(raytracer_core
    src/raytracer/hello.hpp
    src/raytracer/hello.cpp
    src/math/vector.h
    src/math/vector.cpp
    src/colour/colour.h
    src/colour/colour.cpp
    src/colour/to_byte.h
    src/colour/to_byte.cpp
    src/ray/ray.h
    src/ray/ray.cpp
    src/geometry/sphere.h
    src/geometry/sphere.cpp
    src/geometry/hit.h
    src/geometry/shape.h
    src/geometry/plane.h
    src/geometry/plane.cpp
    src/geometry/triangle.h
    src/geometry/triangle.cpp
    src/render/camera.h
    src/render/camera.cpp
    src/render/trace.h
    src/render/trace.cpp
    src/image/image.h
    src/image/image.cpp
    src/material/material.h
    src/material/material.cpp
    src/material/lambert_shader.h
    src/material/lambert_shader.cpp
    src/light/light.h
    src/light/light.cpp
    src/scene/scene.h
    src/scene/scene.cpp
    src/scene/scene_loader.h
    src/scene/scene_loader.cpp
    src/scene/scene_fields.h
    src/scene/scene_fields.cpp
    src/model/obj_loader.h
    src/model/obj_loader.cpp
    src/model/mesh.h
    src/model/mesh.cpp
    src/output/image_saver.h
    src/output/png_saver.h
    src/output/png_saver.cpp
    src/output/jpeg_saver.h
    src/output/jpeg_saver.cpp
)

target_link_libraries(raytracer_core PUBLIC
    project_warnings
PRIVATE
    lodepng
    stb
    json_headers
)

target_include_directories(raytracer_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:include>
)

# ==============================================================================
# Main Executable Demo
# ==============================================================================
add_executable(raytracer
    src/main.cpp
)

target_link_libraries(raytracer PRIVATE
    raytracer_core
)

# Set output directory convenience
set_target_properties(raytracer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# ==============================================================================
# Testing Suite (TDD via Catch2 v3)
# ==============================================================================
include(CTest)

if(BUILD_TESTING)
    include(FetchContent)

    # Fetch Catch2 v3 automatically (zero manual install needed)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.5.2
    )
    FetchContent_MakeAvailable(Catch2)

    add_executable(raytracer_tests
        tests/raytracer/test_hello.cpp
        tests/test_helpers.cpp
        tests/math/test_vector.cpp
        tests/colour/test_colour.cpp
        tests/colour/test_to_byte.cpp
        tests/ray/test_ray.cpp
        tests/geometry/test_sphere.cpp
        tests/geometry/test_plane.cpp
        tests/geometry/test_triangle.cpp
        tests/render/test_camera.cpp
        tests/render/test_trace.cpp
        tests/image/test_image.cpp
        tests/output/test_png_saver.cpp
        tests/output/test_jpeg_saver.cpp
        tests/material/test_material.cpp
        tests/material/test_lambert_shader.cpp
        tests/light/test_light.cpp
        tests/scene/test_scene.cpp
        tests/scene/test_scene_loader.cpp
        tests/model/test_obj_loader.cpp
        tests/model/test_mesh.cpp
    )

    target_include_directories(raytracer_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )

    # Where the scene files used by end-to-end tests live
    target_compile_definitions(raytracer_tests PRIVATE
        SCENES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/scenes"
    )

    target_link_libraries(raytracer_tests PRIVATE
        raytracer_core
        Catch2::Catch2WithMain
        lodepng
        stb
    )

    set_target_properties(raytracer_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )

    # Automatically register Catch2 tests with CTest
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    include(Catch)
    catch_discover_tests(raytracer_tests)
endif()
