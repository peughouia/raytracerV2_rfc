#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <vector>
#include "model/mesh.h"
#include "colour/colour.h"
#include "test_helpers.h"

using math::Vector;
using Catch::Matchers::WithinAbs;

namespace {

// The unit square in the plane z = zPlane, cut as (1, 2, 3) and (1, 3, 4).
// Both triangles face +z: (1, 0, 0) x (1, 1, 0) = (0, 0, 1).
std::vector<TriangleCorners> square(double zPlane) {
    Vector p1(0, 0, zPlane);
    Vector p2(1, 0, zPlane);
    Vector p3(1, 1, zPlane);
    Vector p4(0, 1, zPlane);
    return {{p1, p2, p3}, {p1, p3, p4}};
}

const Colour gold(0.85, 0.65, 0.3);

} // namespace

TEST_CASE("Mesh moves every vertex by its position", "[model][mesh]") {
    // Square at z = 0 moved to z = 5. A ray from z = -1 along +z: t = 6.
    Mesh mesh(square(0), Vector(0, 0, 5), Material(gold));
    REQUIRE(mesh.triangleCount() == 2);

    SECTION("through (0.75, 0.25): the first triangle") {
        auto hit = mesh.hit(Ray(Vector(0.75, 0.25, -1), Vector(0, 0, 1)));
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
        requireVectorsEqual(hit->point, Vector(0.75, 0.25, 5));
        requireVectorsEqual(hit->normal, Vector(0, 0, 1));
        requireColoursEqual(hit->material.colour(), gold);
    }

    SECTION("through (0.25, 0.75): the second triangle") {
        auto hit = mesh.hit(Ray(Vector(0.25, 0.75, -1), Vector(0, 0, 1)));
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
    }

    SECTION("where the square was before it moved, from z = 1 along -z: nothing") {
        REQUIRE_FALSE(mesh.hit(Ray(Vector(0.75, 0.25, 1), Vector(0, 0, -1))).has_value());
    }
}

TEST_CASE("Mesh gives the nearest of its triangles", "[model][mesh]") {
    // Squares at z = 2 and z = 0, moved by (0, 0, 5): z = 7 and z = 5. From z = -1: t = 6.
    std::vector<TriangleCorners> corners = square(2);
    for (const TriangleCorners& t : square(0)) {
        corners.push_back(t);
    }
    Mesh mesh(corners, Vector(0, 0, 5), Material(gold));

    auto hit = mesh.hit(Ray(Vector(0.75, 0.25, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
}

TEST_CASE("Mesh misses", "[model][mesh]") {
    Mesh mesh(square(0), Vector(0, 0, 5), Material(gold));

    SECTION("a ray beside the square, through (2, 2)") {
        REQUIRE_FALSE(mesh.hit(Ray(Vector(2, 2, -1), Vector(0, 0, 1))).has_value());
    }

    SECTION("the square behind the ray: origin z = 10, going +z") {
        REQUIRE_FALSE(mesh.hit(Ray(Vector(0.75, 0.25, 10), Vector(0, 0, 1))).has_value());
    }

    SECTION("an empty model") {
        Mesh empty({}, Vector(0, 0, 5), Material(gold));
        REQUIRE_FALSE(empty.hit(Ray(Vector(0, 0, -1), Vector(0, 0, 1))).has_value());
    }
}
