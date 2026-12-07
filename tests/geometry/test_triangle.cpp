#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <memory>
#include "geometry/triangle.h"
#include "geometry/plane.h"
#include "geometry/hit.h"
#include "scene/scene.h"
#include "material/material.h"
#include "ray/ray.h"
#include "colour/colour.h"
#include "math/vector.h"
#include "test_helpers.h"

using math::Vector;
using Catch::Matchers::WithinAbs;

TEST_CASE("Triangle ray intersection", "[geometry][triangle]") {
    Colour red(1, 0, 0);
    Triangle triangle(Vector(-2, -1, 5), Vector(0, 3, 5), Vector(2, -1, 5), Material(red));

    SECTION("ray hits interior of the triangle") {
        Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

        auto hit = triangle.hit(ray);
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
        requireVectorsEqual(hit->point, Vector(0, 0, 5));
        requireVectorsEqual(hit->normal, Vector(0, 0, -1));
        requireColoursEqual(hit->material.colour(), red);
    }

    SECTION("ray hits a tilted triangle with non-axis-aligned normal") {
        Triangle tilted(Vector(8, 0, 0), Vector(0, 6, 0), Vector(8, 0, 4), Material(red));
        Ray ray(Vector(10, 11, 1), Vector(-3, -4, 0));

        auto hit = tilted.hit(ray);
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(2.0, tolerance));
        requireVectorsEqual(hit->point, Vector(4, 3, 1));
        requireVectorsEqual(hit->normal, Vector(0.6, 0.8, 0));
    }

    SECTION("ray hits on an edge of the triangle") {
        Ray ray(Vector(0, -1, -1), Vector(0, 0, 1));

        auto hit = triangle.hit(ray);
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
        requireVectorsEqual(hit->point, Vector(0, -1, 5));
    }

    SECTION("ray misses below edge AC (u < 0)") {
        Ray ray(Vector(0, -2, -1), Vector(0, 0, 1));

        auto hit = triangle.hit(ray);
        REQUIRE_FALSE(hit.has_value());
    }

    SECTION("ray misses left of edge AB (v < 0)") {
        Ray ray(Vector(-2, 1, -1), Vector(0, 0, 1));

        auto hit = triangle.hit(ray);
        REQUIRE_FALSE(hit.has_value());
    }

    SECTION("ray misses right of edge BC (u + v > 1)") {
        Ray ray(Vector(2, 1, -1), Vector(0, 0, 1));

        auto hit = triangle.hit(ray);
        REQUIRE_FALSE(hit.has_value());
    }

    SECTION("ray parallel to the triangle misses") {
        Ray ray(Vector(0, 0, 0), Vector(1, 0, 0));

        auto hit = triangle.hit(ray);
        REQUIRE_FALSE(hit.has_value());
    }

    SECTION("triangle behind the ray origin misses") {
        Ray ray(Vector(0, 0, 10), Vector(0, 0, 1));

        auto hit = triangle.hit(ray);
        REQUIRE_FALSE(hit.has_value());
    }

    SECTION("ray hitting from behind still hits (double-sided)") {
        Ray ray(Vector(0, 0, 11), Vector(0, 0, -1));

        auto hit = triangle.hit(ray);
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
        requireVectorsEqual(hit->point, Vector(0, 0, 5));
        requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    }
}

TEST_CASE("Scene finds nearest hit with a Triangle", "[scene][triangle]") {
    Colour red(1, 0, 0);
    Colour blue(0, 0, 1);

    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Plane>(Vector(0, 0, 10), Vector(0, 0, -1), Material(blue)));
    scene.add(std::make_unique<Triangle>(Vector(-2, -1, 5), Vector(0, 3, 5), Vector(2, -1, 5), Material(red)));

    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
    auto hit = scene.nearestHit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), red);
}
