#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <sstream>
#include <stdexcept>
#include <string>
#include "model/obj_loader.h"
#include "test_helpers.h"

using math::Vector;

namespace {

std::vector<TriangleCorners> loadText(const std::string& text, std::ostream& warnings) {
    std::istringstream in(text);
    return ObjLoader::load(in, warnings);
}

std::vector<TriangleCorners> loadText(const std::string& text) {
    std::ostringstream warnings;
    return loadText(text, warnings);
}

void requireTriangle(const TriangleCorners& t, const Vector& a, const Vector& b, const Vector& c) {
    requireVectorsEqual(t.a, a);
    requireVectorsEqual(t.b, b);
    requireVectorsEqual(t.c, c);
}

const std::string square =
    "v 0 0 0\n"
    "v 1 0 0\n"
    "v 1 1 0\n"
    "v 0 1 0\n";

} // namespace

TEST_CASE("ObjLoader reads vertices and a triangle", "[model][obj]") {
    auto triangles = loadText(square + "f 1 2 3\n");

    REQUIRE(triangles.size() == 1);
    requireTriangle(triangles[0], Vector(0, 0, 0), Vector(1, 0, 0), Vector(1, 1, 0));
}

TEST_CASE("ObjLoader ignores a vertex's fourth number", "[model][obj]") {
    auto triangles = loadText("v 0 0 0 1\nv 1 0 0 1\nv 0 1 0 1\nf 1 2 3\n");

    REQUIRE(triangles.size() == 1);
    requireTriangle(triangles[0], Vector(0, 0, 0), Vector(1, 0, 0), Vector(0, 1, 0));
}

TEST_CASE("ObjLoader uses only the vertex index of every face form", "[model][obj]") {
    std::string forms = GENERATE(as<std::string>{},
        "f 1 2 3\n", "f 1/1 2/2 3/3\n", "f 1//1 2//2 3//3\n", "f 1/1/1 2/2/2 3/3/3\n");

    auto triangles = loadText(square + forms);

    REQUIRE(triangles.size() == 1);
    requireTriangle(triangles[0], Vector(0, 0, 0), Vector(1, 0, 0), Vector(1, 1, 0));
}

TEST_CASE("ObjLoader counts a negative index back from the last vertex read", "[model][obj]") {
    // -1 is vertex 4 (0, 1, 0), -2 is vertex 3 (1, 1, 0), -4 is vertex 1 (0, 0, 0).
    auto triangles = loadText(square + "f -4 -2 -1\n");

    REQUIRE(triangles.size() == 1);
    requireTriangle(triangles[0], Vector(0, 0, 0), Vector(1, 1, 0), Vector(0, 1, 0));
}

TEST_CASE("ObjLoader cuts a face of more than 3 vertices as a fan from its first", "[model][obj]") {
    SECTION("a square: (1, 2, 3) and (1, 3, 4)") {
        auto triangles = loadText(square + "f 1 2 3 4\n");

        REQUIRE(triangles.size() == 2);
        requireTriangle(triangles[0], Vector(0, 0, 0), Vector(1, 0, 0), Vector(1, 1, 0));
        requireTriangle(triangles[1], Vector(0, 0, 0), Vector(1, 1, 0), Vector(0, 1, 0));
    }

    SECTION("a pentagon: 5 - 2 = 3 triangles") {
        auto triangles = loadText(square + "v 0.5 1.5 0\nf 1 2 3 5 4\n");
        REQUIRE(triangles.size() == 3);
    }

    SECTION("a cube of 6 square faces: 12 triangles") {
        std::string cube =
            "v -1 -1 -1\nv 1 -1 -1\nv 1 1 -1\nv -1 1 -1\n"
            "v -1 -1 1\nv 1 -1 1\nv 1 1 1\nv -1 1 1\n"
            "f 1 2 3 4\nf 5 8 7 6\nf 1 5 6 2\nf 2 6 7 3\nf 3 7 8 4\nf 5 1 4 8\n";
        REQUIRE(loadText(cube).size() == 12);
    }
}

TEST_CASE("ObjLoader ignores comments, empty lines and the listed keywords without a word", "[model][obj]") {
    std::ostringstream warnings;
    auto triangles = loadText(
        "# a comment\n"
        "\n"
        "mtllib cube.mtl\n"
        "o Cube\n"
        "g group\n"
        "s off\n"
        "usemtl red\n"
        "vt 0.5 0.5\n"
        "vn 0 0 1\n" +
        square + "f 1 2 3\n",
        warnings);

    REQUIRE(triangles.size() == 1);
    REQUIRE(warnings.str().empty());
}

TEST_CASE("ObjLoader ignores any other line, with a warning", "[model][obj]") {
    std::ostringstream warnings;
    auto triangles = loadText(square + "l 1 2\nf 1 2 3\n", warnings);

    REQUIRE(triangles.size() == 1);
    REQUIRE(warnings.str().find("\"l\"") != std::string::npos);
}

TEST_CASE("ObjLoader refuses a broken model", "[model][obj]") {
    SECTION("a face of fewer than 3 vertices") {
        REQUIRE_THROWS_AS(loadText(square + "f 1 2\n"), std::runtime_error);
    }

    SECTION("an index that names no vertex: 5 of 4") {
        REQUIRE_THROWS_AS(loadText(square + "f 1 2 5\n"), std::runtime_error);
    }

    SECTION("a negative index past the first vertex: -5 of 4") {
        REQUIRE_THROWS_AS(loadText(square + "f -5 1 2\n"), std::runtime_error);
    }

    SECTION("index 0: indices start at 1") {
        REQUIRE_THROWS_AS(loadText(square + "f 0 1 2\n"), std::runtime_error);
    }

    SECTION("a vertex with two numbers") {
        REQUIRE_THROWS_AS(loadText("v 1 2\n"), std::runtime_error);
    }
}

TEST_CASE("ObjLoader refuses a model it cannot find", "[model][obj]") {
    std::ostringstream warnings;
    REQUIRE_THROWS_AS(ObjLoader::loadFile("no/such/model.obj", warnings), std::runtime_error);
}
