#include <iostream>
#include <memory>
#include <string>
#include "math/vector.h"
#include "colour/colour.h"
// #include "geometry/sphere.h"
#include "geometry/plane.h"
#include "geometry/triangle.h"
#include "scene/scene.h"
#include "render/camera.h"
#include "image/image.h"
#include "output/jpeg_saver.h"
#include "material/material.h"

using math::Vector;

int main() {
    Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2.0);

    Scene scene(Vector(-1, 1, -1));
    // scene.add(std::make_unique<Sphere>(Vector(-2.5, -2.0, 9.0), 3.0, Material(Colour(1, 0, 0))));
    scene.add(std::make_unique<Plane>(Vector(0, -5, 0), Vector(0, 1, 0), Material(Colour(0.8, 0.8, 0.8))));
    scene.add(std::make_unique<Triangle>(
        Vector(-4.0, -3.0, 9.0),   
        Vector(0.0, 4.0, 9.0),     
        Vector(4.0, -3.0, 9.0),
        Material(Colour(0.2, 0.5, 1.0))
    ));

    Image image = camera.render(scene, 400, 300);

    const std::string path = "image.jpg";
    JpegSaver saver;
    saver.save(image, path);

    std::cout << path << "\n";

    return 0;
}
