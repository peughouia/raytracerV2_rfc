#pragma once

#include <initializer_list>
#include <ostream>
#include <string>

#include <nlohmann/json.hpp>

#include "colour/colour.h"
#include "math/vector.h"

// Internal to the scene loader: only src/scene/ includes this header, so the rest
// of the code never sees nlohmann/json (docs/adr/0012-read-scene-files-nlohmann-json.md).

// Throws the error that refuses a scene file (RFC part 01): it names the field and why.
// An empty field means the file as a whole.
[[noreturn]] void refuseScene(const std::string& field, const std::string& why);

// Parses a scene file's text, refusing text that is not JSON and a field repeated
// in the same object, which nlohmann/json alone would keep without a word.
nlohmann::json parseSceneText(const std::string& text);

// Reads the typed values of a parsed scene file, refusing what RFC part 01 forbids.
// `path` arguments name the value being read, such as "objects[0].material.colour".
class SceneFields {
public:
    explicit SceneFields(std::ostream& warnings);

    // Reads `version`, if any, and refuses an unknown major version. From then on,
    // checkFields ignores unknown fields, with a warning, when the minor version is newer.
    void readVersion(const nlohmann::json& file);

    // Refuses a field not in `known`, except in a file of a newer minor version.
    void checkFields(const nlohmann::json& object, const std::string& path,
                     std::initializer_list<const char*> known);

    static std::string join(const std::string& path, const std::string& name);
    static void requireObject(const nlohmann::json& value, const std::string& path);

    // A pointer, not a reference: GCC 14 warns of a dangling reference when a function
    // returning a reference is given a temporary string, as the paths here often are.
    static const nlohmann::json* field(const nlohmann::json& object, const std::string& path, const char* name);

    static double number(const nlohmann::json& value, const std::string& path);
    static int integer(const nlohmann::json& value, const std::string& path, int minimum);
    static double fraction(const nlohmann::json& value, const std::string& path);
    static double positive(const nlohmann::json& value, const std::string& path);

    math::Vector vector(const nlohmann::json& value, const std::string& path);
    math::Vector nonZeroVector(const nlohmann::json& value, const std::string& path);

    // Every component between 0 and 1: refused, never clamped.
    Colour colour(const nlohmann::json& value, const std::string& path);

private:
    std::ostream& _warnings;
    bool _newerMinor = false;
    std::string _version = "1.0";
};
