#include <exception>
#include <iostream>
#include <string>
#include "image/image.h"
#include "output/png_saver.h"
#include "scene/scene_loader.h"

// Renders a scene file (RFC part 01) to a PNG.
// usage: raytracer <scene.json> [output.png]
int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cerr << "usage: raytracer <scene.json> [output.png]\n";
        return 2;
    }
    const std::string scenePath = argv[1];
    const std::string outputPath = argc == 3 ? argv[2] : "image.png";

    try {
        LoadedScene loaded = SceneLoader::loadFile(scenePath, std::cerr);
        Image image = loaded.camera.render(loaded.scene, loaded.width, loaded.height);
        PngSaver saver;
        saver.save(image, outputPath);
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }

    std::cout << outputPath << "\n";
    return 0;
}
