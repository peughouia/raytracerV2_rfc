target_sources(raytracer_tests PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/test_helpers.cpp
    ${CMAKE_CURRENT_LIST_DIR}/math/test_vector.cpp
    ${CMAKE_CURRENT_LIST_DIR}/colour/test_colour.cpp
    ${CMAKE_CURRENT_LIST_DIR}/ray/test_ray.cpp
    ${CMAKE_CURRENT_LIST_DIR}/geometry/test_sphere.cpp
    ${CMAKE_CURRENT_LIST_DIR}/geometry/test_plane.cpp
    ${CMAKE_CURRENT_LIST_DIR}/geometry/test_triangle.cpp
    ${CMAKE_CURRENT_LIST_DIR}/render/test_camera.cpp
    ${CMAKE_CURRENT_LIST_DIR}/render/test_trace.cpp
    ${CMAKE_CURRENT_LIST_DIR}/image/test_image.cpp
    ${CMAKE_CURRENT_LIST_DIR}/output/test_png_saver.cpp
    ${CMAKE_CURRENT_LIST_DIR}/output/test_jpeg_saver.cpp
    ${CMAKE_CURRENT_LIST_DIR}/material/test_material.cpp
    ${CMAKE_CURRENT_LIST_DIR}/material/test_lambert_shader.cpp
    ${CMAKE_CURRENT_LIST_DIR}/light/test_light.cpp
    ${CMAKE_CURRENT_LIST_DIR}/scene/test_scene.cpp
)

target_include_directories(raytracer_tests PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)
