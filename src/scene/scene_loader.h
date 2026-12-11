#pragma once

#include <map>
#include <ostream>
#include <string>
#include "render/camera.h"
#include "scene/scene.h"

// Everything a scene file says (RFC part 01, version 1.0), ready to render.
struct LoadedScene {
    int width;
    int height;
    Camera camera;
    int reflections;  // read and checked; used by the reflection rules (RFC part 02)
    double ambient;   // read and checked; used by the shadow and ambient rules (RFC part 02)
    Scene scene;      // background, sun (as toLight, normalised) and every object
};

// The OBJ files a controller sends with a scene (RFC part 04): each path, exactly as the
// scene's `obj` field writes it, and the file's bytes.
using SentFiles = std::map<std::string, std::string>;

// Reads a scene file as RFC part 01 defines it.
// A file it must refuse throws std::runtime_error, whose message names the field and why:
// the controller then does not start the render.
// Warnings (a field ignored from a newer minor version, an OBJ line ignored) go to `warnings`.
class SceneLoader {
public:
    // Models (`obj`) are found from the folder that holds the scene file.
    static LoadedScene loadFile(const std::string& path, std::ostream& warnings);

    // The scene file's text; models are found from `folder`.
    static LoadedScene load(const std::string& text, const std::string& folder, std::ostream& warnings);

    // A worker's side of RFC part 04: the scene's text and the OBJ files sent with it.
    // Models come only from `files`, matched by their exact path: the disk is never read.
    static LoadedScene loadWithSentFiles(const std::string& text, const SentFiles& files, std::ostream& warnings);
};
