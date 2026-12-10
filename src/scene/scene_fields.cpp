#include "scene/scene_fields.h"

#include <cmath>
#include <limits>
#include <regex>
#include <set>
#include <stdexcept>
#include <vector>

using json = nlohmann::json;
using math::Vector;

void refuseScene(const std::string& field, const std::string& why) {
    throw std::runtime_error("scene refused: " + (field.empty() ? std::string("file") : field) + ": " + why);
}

json parseSceneText(const std::string& text) {
    std::vector<std::set<std::string>> openObjects;
    std::string repeated;

    json::parser_callback_t callback = [&](int, json::parse_event_t event, json& parsed) {
        if (event == json::parse_event_t::object_start) {
            openObjects.emplace_back();
        } else if (event == json::parse_event_t::object_end) {
            openObjects.pop_back();
        } else if (event == json::parse_event_t::key) {
            std::string key = parsed.get<std::string>();
            if (!openObjects.back().insert(key).second && repeated.empty()) {
                repeated = key;
            }
        }
        return true;
    };

    json document;
    try {
        document = json::parse(text, callback);
    } catch (const json::exception& error) {
        refuseScene("", std::string("not valid JSON: ") + error.what());
    }
    if (!repeated.empty()) {
        refuseScene(repeated, "appears twice in the same object");
    }
    return document;
}

SceneFields::SceneFields(std::ostream& warnings) : _warnings(warnings) {}

void SceneFields::readVersion(const json& file) {
    auto found = file.find("version");
    if (found == file.end()) {
        return;  // no version: "1.0"
    }
    if (!found->is_string()) {
        refuseScene("version", "must be a string \"MAJOR.MINOR\"");
    }
    std::smatch parts;
    std::string version = found->get<std::string>();
    if (!std::regex_match(version, parts, std::regex(R"((\d+)\.(\d+))"))) {
        refuseScene("version", "\"" + version + "\" is not \"MAJOR.MINOR\"");
    }
    if (parts[1].str() != "1") {
        refuseScene("version", "major version " + parts[1].str() + " is unknown to this reader, which reads 1");
    }
    // This reader knows version 1.0: any minor above 0 is newer.
    _newerMinor = parts[2].str().find_first_not_of('0') != std::string::npos;
    _version = version;
}

void SceneFields::checkFields(const json& object, const std::string& path, std::initializer_list<const char*> known) {
    for (auto it = object.begin(); it != object.end(); ++it) {
        bool isKnown = false;
        for (const char* name : known) {
            isKnown = isKnown || it.key() == name;
        }
        if (isKnown) {
            continue;
        }
        if (!_newerMinor) {
            refuseScene(join(path, it.key()), "unknown field");
        }
        _warnings << "warning: " << join(path, it.key()) << ": unknown field ignored (version " << _version << ")\n";
    }
}

std::string SceneFields::join(const std::string& path, const std::string& name) {
    return path.empty() ? name : path + "." + name;
}

void SceneFields::requireObject(const json& value, const std::string& path) {
    if (!value.is_object()) {
        refuseScene(path, "must be an object");
    }
}

const json* SceneFields::field(const json& object, const std::string& path, const char* name) {
    auto found = object.find(name);
    if (found == object.end()) {
        refuseScene(join(path, name), "is required and missing");
    }
    return &*found;
}

double SceneFields::number(const json& value, const std::string& path) {
    if (!value.is_number()) {
        refuseScene(path, "must be a number");
    }
    return value.get<double>();
}

int SceneFields::integer(const json& value, const std::string& path, int minimum) {
    double n = number(value, path);
    if (std::floor(n) != n) {
        refuseScene(path, "must be a whole number");
    }
    if (n < minimum) {
        refuseScene(path, "must be " + std::to_string(minimum) + " or more");
    }
    if (n > std::numeric_limits<int>::max()) {
        refuseScene(path, "is too large");
    }
    return static_cast<int>(n);
}

double SceneFields::fraction(const json& value, const std::string& path) {
    double n = number(value, path);
    if (n < 0.0 || n > 1.0) {
        refuseScene(path, "must be between 0 and 1");
    }
    return n;
}

double SceneFields::positive(const json& value, const std::string& path) {
    double n = number(value, path);
    if (n <= 0.0) {
        refuseScene(path, "must be above 0");
    }
    return n;
}

Vector SceneFields::vector(const json& value, const std::string& path) {
    requireObject(value, path);
    checkFields(value, path, {"x", "y", "z"});
    return Vector(number(*field(value, path, "x"), join(path, "x")),
                  number(*field(value, path, "y"), join(path, "y")),
                  number(*field(value, path, "z"), join(path, "z")));
}

Vector SceneFields::nonZeroVector(const json& value, const std::string& path) {
    Vector v = vector(value, path);
    if (v.x() == 0.0 && v.y() == 0.0 && v.z() == 0.0) {
        refuseScene(path, "must not be zero");
    }
    return v;
}

Colour SceneFields::colour(const json& value, const std::string& path) {
    requireObject(value, path);
    checkFields(value, path, {"r", "g", "b"});
    return Colour(fraction(*field(value, path, "r"), join(path, "r")),
                  fraction(*field(value, path, "g"), join(path, "g")),
                  fraction(*field(value, path, "b"), join(path, "b")));
}
