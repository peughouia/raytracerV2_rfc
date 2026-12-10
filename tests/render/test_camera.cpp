#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <memory>
#include "render/camera.h"
#include "scene/scene.h"
#include "geometry/sphere.h"
#include "material/material.h"
#include "image/image.h"
#include "colour/colour.h"
#include "test_helpers.h"

using math::Vector;

TEST_CASE("Camera ray through centre", "[render][camera]") {
    SECTION("Camera at (0, 0, -1) facing (0, 0, 0)") {
        Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2.0);
        Ray ray = camera.rayThroughPixel(0, 0, 1, 1);

        requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
        requireVectorsEqual(ray.direction(), Vector(0, 0, 1));
    }

    SECTION("Camera at (1, 2, -1) facing (4, 6, -1)") {
        Camera camera(Vector(1, 2, -1), Vector(4, 6, -1), 2.0);
        Ray ray = camera.rayThroughPixel(0, 0, 1, 1);

        requireVectorsEqual(ray.origin(), Vector(1, 2, -1));
        requireVectorsEqual(ray.direction(), Vector(3, 4, 0));
    }
}

TEST_CASE("Camera ray through pixel", "[render][camera]") {
    Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 5.0);
    int width = 5;
    int height = 3;

    SECTION("Pixel (2, 1) in the centre has direction (0, 0, 1)") {
        Ray ray = camera.rayThroughPixel(2, 1, width, height);
        requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
        requireVectorsEqual(ray.direction(), Vector(0, 0, 1));
    }

    SECTION("Pixel (4, 0) top right has direction (2, 1, 1)") {
        Ray ray = camera.rayThroughPixel(4, 0, width, height);
        requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
        requireVectorsEqual(ray.direction(), Vector(2, 1, 1));
    }

    SECTION("Pixel (0, 2) bottom left has direction (-2, -1, 1)") {
        Ray ray = camera.rayThroughPixel(0, 2, width, height);
        requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
        requireVectorsEqual(ray.direction(), Vector(-2, -1, 1));
    }
}

TEST_CASE("Camera render image of sphere", "[render][camera]") {
    Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 5.0);
    Colour red(1, 0, 0);
    Colour shadedRed(0.8, 0, 0);
    Colour black(0, 0, 0);
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 6), 5.0, Material(red)));

    Image image = camera.render(scene, 5, 3);

    REQUIRE(image.width() == 5);
    REQUIRE(image.height() == 3);

    for (int row = 0; row < image.height(); ++row) {
        for (int col = 0; col < image.width(); ++col) {
            if (col == 2 && row == 1) {
                requireColoursEqual(image.pixel(col, row), red);
            } else if ((col == 2 && row == 0) ||
                       (col == 1 && row == 1) ||
                       (col == 3 && row == 1) ||
                       (col == 2 && row == 2)) {
                requireColoursEqual(image.pixel(col, row), shadedRed);
            } else {
                requireColoursEqual(image.pixel(col, row), black);
            }
        }
    }
}

TEST_CASE("Camera looking along +x keeps a level screen", "[render][camera]") {
    // forward = (1, 0, 0), right = y x forward = (0, 0, -1), up = forward x right = (0, 1, 0).
    // Screen width 2 over 2 x 1 pixels: pixel size 1, column 0 at x = -0.5, column 1 at x = +0.5.
    Camera camera(Vector(0, 0, 0), Vector(1, 0, 0), 2.0);

    SECTION("column 0: (1, 0, 0) - 0.5 * (0, 0, -1) = (1, 0, 0.5)") {
        Ray ray = camera.rayThroughPixel(0, 0, 2, 1);
        requireVectorsEqual(ray.origin(), Vector(0, 0, 0));
        requireVectorsEqual(ray.direction(), Vector(1, 0, 0.5));
    }

    SECTION("column 1: (1, 0, 0) + 0.5 * (0, 0, -1) = (1, 0, -0.5)") {
        Ray ray = camera.rayThroughPixel(1, 0, 2, 1);
        requireVectorsEqual(ray.direction(), Vector(1, 0, -0.5));
    }
}

TEST_CASE("Camera looking down at 45 degrees: screen up tilts towards +z", "[render][camera]") {
    // forward = (0, -1, 1) / sqrt 2, right = y x forward = (1, 0, 0),
    // up = forward x right = (0, 1, 1) / sqrt 2.
    // Screen width sqrt 2 over 1 x 2 pixels: pixel size sqrt 2, row 0 at y = +sqrt 2 / 2.
    // Pixel centre = (0, -1, 1) + (sqrt 2 / 2) * (0, 1, 1) / sqrt 2 = (0, -0.5, 1.5).
    Camera camera(Vector(0, 0, 0), Vector(0, -1, 1), std::sqrt(2.0));
    Ray ray = camera.rayThroughPixel(0, 0, 1, 2);
    requireVectorsEqual(ray.direction(), Vector(0, -0.5, 1.5));
}
