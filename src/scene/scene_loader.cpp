#include "scene/scene_loader.h"

#include <cctype>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/material.h"
#include "model/mesh.h"
#include "model/obj_loader.h"
#include "scene/scene_fields.h"

using json = nlohmann::json;
using math::Vector;
namespace fs = std::filesystem;

namespace {

// Reads the model a mesh names, from its `obj` path as written in the scene.
// Throws std::runtime_error when the model can't be found or read.
using ModelReader = std::function<std::vector<TriangleCorners>(const std::string& obj, std::ostream& warnings)>;

// Builds the scene's parts from a parsed scene file. SceneFields reads and checks
// each value; this class knows what the parts are and how they fit together.
class SceneBuilder {
public:
    SceneBuilder(ModelReader readModel, std::ostream& warnings)
        : _readModel(std::move(readModel)), _warnings(warnings), _fields(warnings) {}

    LoadedScene build(const json& file) {
        SceneFields::requireObject(file, "");
        _fields.readVersion(file);
        _fields.checkFields(file, "", {"version", "image", "camera", "reflections", "ambient", "background", "sun", "objects"});

        const json& image = *SceneFields::field(file, "", "image");
        SceneFields::requireObject(image, "image");
        _fields.checkFields(image, "image", {"width", "height"});
        int width = SceneFields::integer(*SceneFields::field(image, "image", "width"), "image.width", 1);
        int height = SceneFields::integer(*SceneFields::field(image, "image", "height"), "image.height", 1);

        Camera camera = buildCamera(*SceneFields::field(file, "", "camera"));
        int reflections = SceneFields::integer(*SceneFields::field(file, "", "reflections"), "reflections", 0);
        double ambient = SceneFields::fraction(*SceneFields::field(file, "", "ambient"), "ambient");
        Colour background = _fields.colour(*SceneFields::field(file, "", "background"), "background");

        Scene scene(toLight(*SceneFields::field(file, "", "sun")), background);
        const json& objects = *SceneFields::field(file, "", "objects");
        if (!objects.is_array()) {
            refuseScene("objects", "must be an array");
        }
        for (std::size_t i = 0; i < objects.size(); ++i) {
            scene.add(buildObject(objects[i], "objects[" + std::to_string(i) + "]"));
        }

        return LoadedScene{width, height, camera, reflections, ambient, std::move(scene)};
    }

private:
    // sun.direction is the way the light travels; the scene wants the way to the sun.
    Vector toLight(const json& sun) {
        SceneFields::requireObject(sun, "sun");
        _fields.checkFields(sun, "sun", {"direction"});
        return -1.0 * _fields.nonZeroVector(*SceneFields::field(sun, "sun", "direction"), "sun.direction");
    }

    Camera buildCamera(const json& camera) {
        SceneFields::requireObject(camera, "camera");
        _fields.checkFields(camera, "camera", {"eye", "screenCentre", "screenWidth"});
        Vector eye = _fields.vector(*SceneFields::field(camera, "camera", "eye"), "camera.eye");
        Vector screenCentre = _fields.vector(*SceneFields::field(camera, "camera", "screenCentre"), "camera.screenCentre");
        double screenWidth = SceneFields::positive(*SceneFields::field(camera, "camera", "screenWidth"), "camera.screenWidth");

        Vector look = screenCentre - eye;
        if (look.x() == 0.0 && look.y() == 0.0 && look.z() == 0.0) {
            refuseScene("camera.screenCentre", "must not be equal to camera.eye");
        }
        if (look.x() == 0.0 && look.z() == 0.0) {
            refuseScene("camera", "looks straight up or down: a level screen has no meaning");
        }
        return Camera(eye, screenCentre, screenWidth);
    }

    Material buildMaterial(const json& material, const std::string& path) {
        SceneFields::requireObject(material, path);
        _fields.checkFields(material, path, {"colour", "reflectivity"});
        Colour c = _fields.colour(*SceneFields::field(material, path, "colour"), SceneFields::join(path, "colour"));
        double reflectivity = SceneFields::fraction(*SceneFields::field(material, path, "reflectivity"),
                                                    SceneFields::join(path, "reflectivity"));
        return Material(c, reflectivity);
    }

    std::unique_ptr<Shape> buildObject(const json& object, const std::string& path) {
        SceneFields::requireObject(object, path);
        const json& typeValue = *SceneFields::field(object, path, "type");
        if (!typeValue.is_string()) {
            refuseScene(SceneFields::join(path, "type"), "must be a string");
        }
        std::string type = typeValue.get<std::string>();

        // An unknown type is always refused, whatever the version: leaving it out changes the image.
        if (type == "sphere") {
            _fields.checkFields(object, path, {"type", "name", "position", "material", "radius"});
        } else if (type == "plane") {
            _fields.checkFields(object, path, {"type", "name", "position", "material", "normal"});
        } else if (type == "mesh") {
            _fields.checkFields(object, path, {"type", "name", "position", "material", "obj"});
        } else {
            refuseScene(SceneFields::join(path, "type"), "\"" + type + "\" is unknown: sphere, plane or mesh");
        }

        auto name = object.find("name");
        if (name != object.end() && !name->is_string()) {
            refuseScene(SceneFields::join(path, "name"), "must be a string");
        }
        Vector position = _fields.vector(*SceneFields::field(object, path, "position"), SceneFields::join(path, "position"));
        Material material = buildMaterial(*SceneFields::field(object, path, "material"), SceneFields::join(path, "material"));

        if (type == "sphere") {
            double radius = SceneFields::positive(*SceneFields::field(object, path, "radius"), SceneFields::join(path, "radius"));
            return std::make_unique<Sphere>(position, radius, material);
        }
        if (type == "plane") {
            Vector normal = _fields.nonZeroVector(*SceneFields::field(object, path, "normal"), SceneFields::join(path, "normal"));
            return std::make_unique<Plane>(position, normal.normalised(), material);
        }
        return buildMesh(*SceneFields::field(object, path, "obj"), SceneFields::join(path, "obj"), position, material);
    }

    std::unique_ptr<Shape> buildMesh(const json& objValue, const std::string& path,
                                     const Vector& position, const Material& material) {
        if (!objValue.is_string()) {
            refuseScene(path, "must be a string");
        }
        std::string obj = objValue.get<std::string>();
        checkModelPath(obj, path);

        std::vector<TriangleCorners> corners;
        try {
            corners = _readModel(obj, _warnings);
        } catch (const std::runtime_error& error) {
            refuseScene(path, error.what());
        }
        return std::make_unique<Mesh>(corners, position, material);
    }

    // A relative path, with / between folders, that stays in the scene's folder.
    static void checkModelPath(const std::string& obj, const std::string& path) {
        if (obj.empty()) {
            refuseScene(path, "must not be empty");
        }
        bool hasDrive = obj.size() >= 2 && std::isalpha(static_cast<unsigned char>(obj[0])) && obj[1] == ':';
        if (obj[0] == '/' || obj[0] == '\\' || hasDrive) {
            refuseScene(path, "\"" + obj + "\" is an absolute path: it must be relative to the scene's folder");
        }
        if (obj.find('\\') != std::string::npos) {
            refuseScene(path, "\"" + obj + "\" must use / between folders");
        }
        std::stringstream folders(obj);
        std::string folder;
        while (std::getline(folders, folder, '/')) {
            if (folder == "..") {
                refuseScene(path, "\"" + obj + "\" leaves the scene's folder");
            }
        }
    }

    ModelReader _readModel;
    std::ostream& _warnings;
    SceneFields _fields;
};

} // namespace

LoadedScene SceneLoader::load(const std::string& text, const std::string& folder, std::ostream& warnings) {
    json file = parseSceneText(text);
    ModelReader fromFolder = [folder](const std::string& obj, std::ostream& out) {
        return ObjLoader::loadFile((fs::path(folder) / fs::path(obj)).string(), out);
    };
    SceneBuilder builder(fromFolder, warnings);
    return builder.build(file);
}

LoadedScene SceneLoader::loadWithSentFiles(const std::string& text, const SentFiles& files, std::ostream& warnings) {
    json file = parseSceneText(text);
    ModelReader fromSentFiles = [&files](const std::string& obj, std::ostream& out) {
        auto sent = files.find(obj);
        if (sent == files.end()) {
            throw std::runtime_error("the model " + obj + " was not sent with the scene");
        }
        std::istringstream model(sent->second);
        try {
            return ObjLoader::load(model, out);
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(obj + ": " + error.what());
        }
    };
    SceneBuilder builder(fromSentFiles, warnings);
    return builder.build(file);
}

LoadedScene SceneLoader::loadFile(const std::string& path, std::ostream& warnings) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        refuseScene("", "cannot read the scene file " + path);
    }
    std::stringstream text;
    text << in.rdbuf();
    return load(text.str(), fs::path(path).parent_path().string(), warnings);
}
