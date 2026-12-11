#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include "scene/scene_loader.h"
#include "render/trace.h"
#include "image/image.h"
#include "test_helpers.h"

using math::Vector;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;

namespace {

// set-1 without its meshes, at 4 x 2 pixels: a mirror sphere and the floor.
const std::string base = R"({
  "image": { "width": 4, "height": 2 },
  "camera": {
    "eye": { "x": 0, "y": 0, "z": -1 },
    "screenCentre": { "x": 0, "y": 0, "z": 0 },
    "screenWidth": 1
  },
  "reflections": 4,
  "ambient": 0.1,
  "background": { "r": 0.45, "g": 0.62, "b": 0.85 },
  "sun": { "direction": { "x": 1, "y": -1.5, "z": 0.8 } },
  "objects": [
    {
      "type": "sphere",
      "name": "mirror",
      "position": { "x": -2.7, "y": 0, "z": 8 },
      "radius": 1,
      "material": { "colour": { "r": 0.1, "g": 0.4, "b": 0.45 }, "reflectivity": 0.6 }
    },
    {
      "type": "plane",
      "name": "floor",
      "position": { "x": 0, "y": -1, "z": 0 },
      "normal": { "x": 0, "y": 1, "z": 0 },
      "material": { "colour": { "r": 0.5, "g": 0.5, "b": 0.5 }, "reflectivity": 0.3 }
    }
  ]
})";

// base, with the one place `from` stands replaced by `to`.
std::string with(const std::string& from, const std::string& to) {
    std::size_t at = base.find(from);
    REQUIRE(at != std::string::npos);
    REQUIRE(base.find(from, at + 1) == std::string::npos);
    std::string text = base;
    return text.replace(at, from.size(), to);
}

LoadedScene load(const std::string& text, std::ostream& warnings) {
    return SceneLoader::load(text, ".", warnings);
}

LoadedScene load(const std::string& text) {
    std::ostringstream warnings;
    return load(text, warnings);
}

void requireRefused(const std::string& text, const std::string& field) {
    REQUIRE_THROWS_WITH(load(text), ContainsSubstring(field));
}

// A fresh folder in the system's temporary folder, removed at the end of the test.
class TemporaryFolder {
public:
    explicit TemporaryFolder(const std::string& name)
        : _path(std::filesystem::temp_directory_path() / name) {
        std::filesystem::remove_all(_path);
        std::filesystem::create_directories(_path / "models");
    }
    ~TemporaryFolder() {
        std::error_code ignored;
        std::filesystem::remove_all(_path, ignored);
    }
    const std::filesystem::path& path() const { return _path; }

    void write(const std::string& name, const std::string& text) const {
        std::ofstream(_path / name) << text;
    }

private:
    std::filesystem::path _path;
};

} // namespace

TEST_CASE("SceneLoader reads every top-level field", "[scene][loader]") {
    LoadedScene loaded = load(base);

    REQUIRE(loaded.width == 4);
    REQUIRE(loaded.height == 2);
    REQUIRE(loaded.reflections == 4);
    REQUIRE_THAT(loaded.ambient, WithinAbs(0.1, tolerance));
    requireColoursEqual(loaded.scene.background(), Colour(0.45, 0.62, 0.85));
}

TEST_CASE("SceneLoader turns the sun's direction into a normalised way to the sun", "[scene][loader]") {
    // direction (1, -1.5, 0.8), length sqrt(1 + 2.25 + 0.64) = sqrt(3.89).
    // The way to the sun is the opposite: (-1, 1.5, -0.8) / sqrt(3.89).
    LoadedScene loaded = load(base);
    double length = std::sqrt(3.89);

    requireVectorsEqual(loaded.scene.toLight(), Vector(-1 / length, 1.5 / length, -0.8 / length));
}

TEST_CASE("SceneLoader builds the camera", "[scene][loader]") {
    // eye (0, 0, -1), screen centre (0, 0, 0), width 1, 4 x 2 pixels: pixel size 0.25.
    // Pixel (0, 0): x = (0.5 - 2) * 0.25 = -0.375, y = (1 - 0.5) * 0.25 = 0.125.
    LoadedScene loaded = load(base);
    Ray ray = loaded.camera.rayThroughPixel(0, 0, loaded.width, loaded.height);

    requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
    requireVectorsEqual(ray.direction(), Vector(-0.375, 0.125, 1));
}

TEST_CASE("SceneLoader builds every object with its material", "[scene][loader]") {
    LoadedScene loaded = load(base);

    SECTION("the sphere: centre (-2.7, 0, 8), radius 1; from (-2.7, 0, -1) along +z, t = 8") {
        auto hit = loaded.scene.nearestHit(Ray(Vector(-2.7, 0, -1), Vector(0, 0, 1)));
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(8.0, tolerance));
        requireColoursEqual(hit->material.colour(), Colour(0.1, 0.4, 0.45));
        REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.6, tolerance));
    }

    SECTION("the floor: y = -1, facing +y; from (0, 0, -1) going down, t = 1") {
        auto hit = loaded.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, -1, 0)));
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(1.0, tolerance));
        requireVectorsEqual(hit->normal, Vector(0, 1, 0));
        REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.3, tolerance));
    }
}

TEST_CASE("SceneLoader normalises a plane's normal", "[scene][loader]") {
    LoadedScene loaded = load(with(R"("normal": { "x": 0, "y": 1, "z": 0 })", R"("normal": { "x": 0, "y": 5, "z": 0 })"));

    auto hit = loaded.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, -1, 0)));
    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->normal, Vector(0, 1, 0));
}

TEST_CASE("SceneLoader: the smallest valid scene is all sky", "[scene][loader]") {
    std::string text = R"({
      "version": "1.0",
      "image": { "width": 320, "height": 180 },
      "camera": {
        "eye": { "x": 0, "y": 0, "z": -1 },
        "screenCentre": { "x": 0, "y": 0, "z": 0 },
        "screenWidth": 1
      },
      "reflections": 0,
      "ambient": 0.1,
      "background": { "r": 0.45, "g": 0.62, "b": 0.85 },
      "sun": { "direction": { "x": 1, "y": -1.5, "z": 0.8 } },
      "objects": []
    })";
    LoadedScene loaded = load(text);
    REQUIRE(loaded.width == 320);
    REQUIRE(loaded.height == 180);

    // A few pixels: corners and centre.
    const int pixels[][2] = {{0, 0}, {319, 0}, {0, 179}, {319, 179}, {160, 90}};
    for (const auto& pixel : pixels) {
        int column = pixel[0];
        int row = pixel[1];
        Ray ray = loaded.camera.rayThroughPixel(column, row, loaded.width, loaded.height);
        requireColoursEqual(trace(ray, loaded.scene), Colour(0.45, 0.62, 0.85));
    }
}

TEST_CASE("SceneLoader accepts what RFC part 01 allows", "[scene][loader]") {
    SECTION("no version: version 1.0") {
        REQUIRE_NOTHROW(load(base));
    }

    SECTION("version 1.0") {
        REQUIRE_NOTHROW(load(with(R"("image")", R"("version": "1.0", "image")")));
    }

    SECTION("an integer written as a whole double: width 4.0") {
        REQUIRE(load(with(R"("width": 4)", R"("width": 4.0)")).width == 4);
    }

    SECTION("an object without a name") {
        REQUIRE_NOTHROW(load(with(R"("name": "mirror",)", "")));
    }

    SECTION("ambient, reflectivity and colour components at their limits 0 and 1") {
        REQUIRE_NOTHROW(load(with(R"("ambient": 0.1)", R"("ambient": 1)")));
        REQUIRE_NOTHROW(load(with(R"("reflectivity": 0.6)", R"("reflectivity": 1)")));
        REQUIRE_NOTHROW(load(with(R"("r": 0.45)", R"("r": 0)")));
    }

    SECTION("version 1.3 with an unknown top-level field fog: ignored, with a warning that names it") {
        std::ostringstream warnings;
        REQUIRE_NOTHROW(load(with(R"("image")", R"("version": "1.3", "fog": 0.2, "image")"), warnings));
        REQUIRE_THAT(warnings.str(), ContainsSubstring("fog"));
    }

    SECTION("version 1.3 with an unknown field inside an object: ignored too") {
        std::ostringstream warnings;
        std::string text = with(R"("radius": 1,)", R"("radius": 1, "roughness": 0.5,)");
        text.replace(text.find(R"("image")"), 7, R"("version": "1.3", "image")");
        REQUIRE_NOTHROW(load(text, warnings));
        REQUIRE_THAT(warnings.str(), ContainsSubstring("roughness"));
    }
}

TEST_CASE("SceneLoader refuses every file of RFC part 01's table", "[scene][loader]") {
    SECTION("a colour component above 1: background r 1.2") {
        requireRefused(with(R"("r": 0.45)", R"("r": 1.2)"), "background.r");
    }

    SECTION("an unknown major version: 2.0") {
        requireRefused(with(R"("image")", R"("version": "2.0", "image")"), "version");
    }

    SECTION("an unknown object type: cone") {
        requireRefused(with(R"("type": "sphere")", R"("type": "cone")"), "objects[0].type");
    }

    SECTION("a radius of 0") {
        requireRefused(with(R"("radius": 1,)", R"("radius": 0,)"), "objects[0].radius");
    }

    SECTION("an unknown field in a 1.0 file: raduis") {
        requireRefused(with(R"("radius": 1,)", R"("radius": 1, "raduis": 1,)"), "raduis");
    }

    SECTION("a repeated field: radius twice") {
        requireRefused(with(R"("radius": 1,)", R"("radius": 1, "radius": 1,)"), "radius");
    }
}

TEST_CASE("SceneLoader refuses a mesh path outside the scene's folder", "[scene][loader]") {
    auto mesh = [](const std::string& obj) {
        return with(R"("type": "sphere",
      "name": "mirror",
      "position": { "x": -2.7, "y": 0, "z": 8 },
      "radius": 1,)",
                    R"("type": "mesh", "obj": ")" + obj + R"(", "position": { "x": 0, "y": 0, "z": 8 },)");
    };

    SECTION("an absolute path with a drive") {
        requireRefused(mesh("C:/models/monkey.obj"), "objects[0].obj");
    }

    SECTION("an absolute path from the root") {
        requireRefused(mesh("/models/monkey.obj"), "objects[0].obj");
    }

    SECTION("a path that leaves the scene's folder") {
        requireRefused(mesh("../models/monkey.obj"), "objects[0].obj");
    }

    SECTION("a .. folder in the middle") {
        requireRefused(mesh("models/../../monkey.obj"), "objects[0].obj");
    }

    SECTION("a model that can't be found") {
        requireRefused(mesh("models/chair.obj"), "objects[0].obj");
    }
}

TEST_CASE("SceneLoader refuses what else RFC part 01 forbids", "[scene][loader]") {
    SECTION("text that is not JSON") {
        REQUIRE_THROWS_AS(load("{ \"image\": "), std::runtime_error);
    }

    SECTION("a top level that is not an object") {
        REQUIRE_THROWS_AS(load("[]"), std::runtime_error);
    }

    SECTION("a missing required field: ambient") {
        requireRefused(with(R"("ambient": 0.1,)", ""), "ambient");
    }

    SECTION("a value of the wrong type: width \"4\"") {
        requireRefused(with(R"("width": 4)", R"("width": "4")"), "image.width");
    }

    SECTION("an integer field that is not whole: width 4.5") {
        requireRefused(with(R"("width": 4)", R"("width": 4.5)"), "image.width");
    }

    SECTION("a width of 0") {
        requireRefused(with(R"("width": 4)", R"("width": 0)"), "image.width");
    }

    SECTION("reflections below 0") {
        requireRefused(with(R"("reflections": 4)", R"("reflections": -1)"), "reflections");
    }

    SECTION("ambient above 1") {
        requireRefused(with(R"("ambient": 0.1)", R"("ambient": 1.5)"), "ambient");
    }

    SECTION("a colour component below 0, not clamped") {
        requireRefused(with(R"("g": 0.62)", R"("g": -0.1)"), "background.g");
    }

    SECTION("reflectivity above 1") {
        requireRefused(with(R"("reflectivity": 0.6)", R"("reflectivity": 1.1)"), "objects[0].material.reflectivity");
    }

    SECTION("a version that is not MAJOR.MINOR") {
        requireRefused(with(R"("image")", R"("version": "1", "image")"), "version");
    }

    SECTION("an unknown type is refused even from a newer minor version") {
        std::string text = with(R"("type": "sphere")", R"("type": "cone")");
        text.replace(text.find(R"("image")"), 7, R"("version": "1.3", "image")");
        requireRefused(text, "objects[0].type");
    }

    SECTION("a screen centre equal to the eye") {
        requireRefused(with(R"("screenCentre": { "x": 0, "y": 0, "z": 0 })", R"("screenCentre": { "x": 0, "y": 0, "z": -1 })"),
                       "camera.screenCentre");
    }

    SECTION("a camera looking straight up") {
        requireRefused(with(R"("screenCentre": { "x": 0, "y": 0, "z": 0 })", R"("screenCentre": { "x": 0, "y": 5, "z": -1 })"),
                       "camera");
    }

    SECTION("a screen width of 0") {
        requireRefused(with(R"("screenWidth": 1)", R"("screenWidth": 0)"), "camera.screenWidth");
    }

    SECTION("a sun direction of zero") {
        requireRefused(with(R"("direction": { "x": 1, "y": -1.5, "z": 0.8 })", R"("direction": { "x": 0, "y": 0, "z": 0 })"),
                       "sun.direction");
    }

    SECTION("a plane normal of zero") {
        requireRefused(with(R"("normal": { "x": 0, "y": 1, "z": 0 })", R"("normal": { "x": 0, "y": 0, "z": 0 })"),
                       "objects[1].normal");
    }

    SECTION("a vector missing z") {
        requireRefused(with(R"("eye": { "x": 0, "y": 0, "z": -1 })", R"("eye": { "x": 0, "y": 0 })"), "camera.eye.z");
    }

    SECTION("a name that is not a string") {
        requireRefused(with(R"("name": "mirror")", R"("name": 7)"), "objects[0].name");
    }
}

TEST_CASE("SceneLoader reads a mesh from the scene's folder and moves it", "[scene][loader]") {
    // A unit square at z = 0, moved to z = 5. From (0.75, 0.25, -1) along +z: t = 6.
    TemporaryFolder folder("raytracer_test_scene_loader");
    folder.write("models/square.obj",
                 "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n");
    std::string text = R"({
      "image": { "width": 4, "height": 2 },
      "camera": {
        "eye": { "x": 0, "y": 0, "z": -1 },
        "screenCentre": { "x": 0, "y": 0, "z": 0 },
        "screenWidth": 1
      },
      "reflections": 0,
      "ambient": 0.1,
      "background": { "r": 0.45, "g": 0.62, "b": 0.85 },
      "sun": { "direction": { "x": 1, "y": -1.5, "z": 0.8 } },
      "objects": [
        {
          "type": "mesh",
          "name": "square",
          "obj": "models/square.obj",
          "position": { "x": 0, "y": 0, "z": 5 },
          "material": { "colour": { "r": 0.9, "g": 0.12, "b": 0.1 }, "reflectivity": 0 }
        }
      ]
    })";
    folder.write("scene.json", text);

    std::ostringstream warnings;
    LoadedScene loaded = SceneLoader::loadFile((folder.path() / "scene.json").string(), warnings);

    auto hit = loaded.scene.nearestHit(Ray(Vector(0.75, 0.25, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(0.9, 0.12, 0.1));
}

TEST_CASE("SceneLoader refuses a scene file it cannot read", "[scene][loader]") {
    std::ostringstream warnings;
    REQUIRE_THROWS_AS(SceneLoader::loadFile("no/such/scene.json", warnings), std::runtime_error);
}

TEST_CASE("SceneLoader reads the client's set-1 and puts every object where the client's render has it", "[scene][loader][set-1]") {
    std::ostringstream warnings;
    LoadedScene loaded = SceneLoader::loadFile(std::string(SCENES_DIR) + "/set-1/set.json", warnings);

    REQUIRE(loaded.width == 1920);
    REQUIRE(loaded.height == 1080);
    REQUIRE(loaded.reflections == 4);
    REQUIRE_THAT(loaded.ambient, WithinAbs(0.1, tolerance));
    requireColoursEqual(loaded.scene.background(), Colour(0.45, 0.62, 0.85));

    auto hitThroughPixel = [&](int column, int row) {
        return loaded.scene.nearestHit(loaded.camera.rayThroughPixel(column, row, loaded.width, loaded.height));
    };

    // The cube's front face is at z = 7, 8 units from the eye; a pixel is 1/1920 unit on the screen at z = 0.
    // Its right edge x = 3.7 falls on column 960 + (3.7 / 8) * 1920 = 1848: the last red column is 1847.
    // Its top edge y = 1 falls on row 540 - (1 / 8) * 1920 = 300: the first red row is 300 (RFC part 01).
    SECTION("pixel (1847, 300) is the red cube") {
        auto hit = hitThroughPixel(1847, 300);
        REQUIRE(hit.has_value());
        requireColoursEqual(hit->material.colour(), Colour(0.9, 0.12, 0.1));
    }

    SECTION("pixel (1848, 300), right of the cube, is sky") {
        REQUIRE_FALSE(hitThroughPixel(1848, 300).has_value());
    }

    SECTION("pixel (1847, 299), above the cube, is sky") {
        REQUIRE_FALSE(hitThroughPixel(1847, 299).has_value());
    }

    // The mirror's centre (-2.7, 0, 8), 9 units from the eye, falls on column 960 - (2.7 / 9) * 1920 = 384, row 540.
    SECTION("pixel (384, 540) is the mirror ball") {
        auto hit = hitThroughPixel(384, 540);
        REQUIRE(hit.has_value());
        requireColoursEqual(hit->material.colour(), Colour(0.1, 0.4, 0.45));
        REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.6, tolerance));
    }

    SECTION("the client's models give no warning") {
        REQUIRE(warnings.str().empty());
    }
}

// RFC part 01, "Examples", as published on main (PR #27): the smallest valid scene,
// with a sphere, a floor and a cube.
TEST_CASE("SceneLoader reads RFC part 01's published example scene", "[scene][loader][rfc-01]") {
    TemporaryFolder folder("raytracer_test_rfc01_example");
    std::ifstream cube(std::string(SCENES_DIR) + "/set-1/models/cube.obj");
    std::stringstream cubeText;
    cubeText << cube.rdbuf();
    folder.write("models/cube.obj", cubeText.str());

    std::string text = R"({
      "version": "1.0",
      "image": { "width": 320, "height": 180 },
      "camera": {
        "eye": { "x": 0, "y": 0, "z": -1 },
        "screenCentre": { "x": 0, "y": 0, "z": 0 },
        "screenWidth": 1
      },
      "reflections": 0,
      "ambient": 0.1,
      "background": { "r": 0.45, "g": 0.62, "b": 0.85 },
      "sun": { "direction": { "x": 1, "y": -1.5, "z": 0.8 } },
      "objects": [
        {
          "type": "sphere",
          "name": "mirror ball",
          "position": { "x": -2.7, "y": 0, "z": 8 },
          "radius": 1,
          "material": { "colour": { "r": 0.1, "g": 0.6, "b": 0.6 }, "reflectivity": 0.8 }
        },
        {
          "type": "plane",
          "name": "floor",
          "position": { "x": 0, "y": -1, "z": 8 },
          "normal": { "x": 0, "y": 1, "z": 0 },
          "material": { "colour": { "r": 0.5, "g": 0.5, "b": 0.5 }, "reflectivity": 0.3 }
        },
        {
          "type": "mesh",
          "name": "red cube",
          "position": { "x": 2, "y": -1, "z": 8 },
          "obj": "models/cube.obj",
          "material": { "colour": { "r": 0.8, "g": 0.1, "b": 0.1 }, "reflectivity": 0 }
        }
      ]
    })";
    folder.write("scene.json", text);

    std::ostringstream warnings;
    LoadedScene loaded = SceneLoader::loadFile((folder.path() / "scene.json").string(), warnings);

    SECTION("the mirror ball: from (-2.7, 0, -1) along +z, t = 8") {
        auto hit = loaded.scene.nearestHit(Ray(Vector(-2.7, 0, -1), Vector(0, 0, 1)));
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(8.0, tolerance));
        REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.8, tolerance));
    }

    SECTION("the floor: from (0, 0, -1) going down, t = 1") {
        auto hit = loaded.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, -1, 0)));
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(1.0, tolerance));
    }

    SECTION("the cube, vertices at +-1 moved to (2, -1, 8): from (2, -0.5, -1) along +z, its face z = 7 at t = 8") {
        auto hit = loaded.scene.nearestHit(Ray(Vector(2, -0.5, -1), Vector(0, 0, 1)));
        REQUIRE(hit.has_value());
        REQUIRE_THAT(hit->t, WithinAbs(8.0, tolerance));
        requireColoursEqual(hit->material.colour(), Colour(0.8, 0.1, 0.1));
    }
}

// RFC part 04, "scene": a worker receives the scene object and the bytes of every OBJ file
// it names. It reads them with the rules of part 01 and MUST NOT read its own disk.
namespace {

const std::string sceneWithSquare = R"({
  "image": { "width": 4, "height": 2 },
  "camera": {
    "eye": { "x": 0, "y": 0, "z": -1 },
    "screenCentre": { "x": 0, "y": 0, "z": 0 },
    "screenWidth": 1
  },
  "reflections": 0,
  "ambient": 0.1,
  "background": { "r": 0.45, "g": 0.62, "b": 0.85 },
  "sun": { "direction": { "x": 1, "y": -1.5, "z": 0.8 } },
  "objects": [
    {
      "type": "mesh",
      "obj": "models/sent-only/square.obj",
      "position": { "x": 0, "y": 0, "z": 5 },
      "material": { "colour": { "r": 0.9, "g": 0.12, "b": 0.1 }, "reflectivity": 0 }
    }
  ]
})";

const std::string squareObj = "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n";

std::string withObj(const std::string& obj) {
    std::string text = sceneWithSquare;
    const std::string from = "models/sent-only/square.obj";
    return text.replace(text.find(from), from.size(), obj);
}

} // namespace

TEST_CASE("SceneLoader reads a mesh from the files the controller sent, not from the disk", "[scene][loader][rfc-04]") {
    // models/sent-only/square.obj exists nowhere on disk: only in the files sent.
    // The unit square moved to z = 5; from (0.75, 0.25, -1) along +z: t = 6.
    std::ostringstream warnings;
    SentFiles files{{"models/sent-only/square.obj", squareObj}};
    LoadedScene loaded = SceneLoader::loadWithSentFiles(sceneWithSquare, files, warnings);

    auto hit = loaded.scene.nearestHit(Ray(Vector(0.75, 0.25, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6.0, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(0.9, 0.12, 0.1));
}

TEST_CASE("SceneLoader refuses a scene whose model was not sent", "[scene][loader][rfc-04]") {
    std::ostringstream warnings;
    SentFiles none;
    REQUIRE_THROWS_WITH(SceneLoader::loadWithSentFiles(sceneWithSquare, none, warnings),
                        ContainsSubstring("objects[0].obj"));
}

TEST_CASE("SceneLoader matches a sent file by its exact path", "[scene][loader][rfc-04]") {
    // part 04: each path MUST be exactly the obj string, character for character.
    std::ostringstream warnings;
    SentFiles files{{"models/sent-only/Square.obj", squareObj}};
    REQUIRE_THROWS_WITH(SceneLoader::loadWithSentFiles(sceneWithSquare, files, warnings),
                        ContainsSubstring("objects[0].obj"));
}

TEST_CASE("SceneLoader keeps every rule of part 01 for a scene that was sent", "[scene][loader][rfc-04]") {
    std::ostringstream warnings;

    SECTION("a path that leaves the scene's folder is refused, even when that file was sent") {
        SentFiles files{{"../square.obj", squareObj}};
        REQUIRE_THROWS_WITH(SceneLoader::loadWithSentFiles(withObj("../square.obj"), files, warnings),
                            ContainsSubstring("objects[0].obj"));
    }

    SECTION("an unknown field is refused, not ignored") {
        SentFiles files{{"models/sent-only/square.obj", squareObj}};
        std::string text = sceneWithSquare;
        text.replace(text.find(R"("reflections")"), 13, R"("raduis": 1, "reflections")");
        REQUIRE_THROWS_WITH(SceneLoader::loadWithSentFiles(text, files, warnings), ContainsSubstring("raduis"));
    }

    SECTION("a broken model that was sent is refused") {
        SentFiles files{{"models/sent-only/square.obj", "v 0 0 0\nf 1 2 3\n"}};
        REQUIRE_THROWS_WITH(SceneLoader::loadWithSentFiles(sceneWithSquare, files, warnings),
                            ContainsSubstring("objects[0].obj"));
    }
}
