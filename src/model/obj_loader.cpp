#include "model/obj_loader.h"

#include <charconv>
#include <cstddef>
#include <fstream>
#include <sstream>
#include <stdexcept>

using math::Vector;

namespace {

std::runtime_error lineError(int lineNumber, const std::string& why) {
    return std::runtime_error("OBJ line " + std::to_string(lineNumber) + ": " + why);
}

bool isSilentlyIgnored(const std::string& keyword) {
    return keyword == "vt" || keyword == "vn" || keyword == "o" || keyword == "g" ||
           keyword == "s" || keyword == "mtllib" || keyword == "usemtl";
}

Vector readVertex(std::istringstream& fields, int lineNumber) {
    double x = 0;
    double y = 0;
    double z = 0;
    if (!(fields >> x >> y >> z)) {
        throw lineError(lineNumber, "a vertex needs three numbers");
    }
    return Vector(x, y, z);
}

// The vertex index of one face corner (i, i/t, i//n or i/t/n), as written: 1-based or negative.
long readIndex(const std::string& corner, int lineNumber) {
    std::string first = corner.substr(0, corner.find('/'));
    long index = 0;
    const char* begin = first.data();
    const char* end = first.data() + first.size();
    auto [last, error] = std::from_chars(begin, end, index);
    if (error != std::errc() || last != end || index == 0) {
        throw lineError(lineNumber, "\"" + corner + "\" is not a vertex index");
    }
    return index;
}

// A face's corners as 0-based positions, checked against the vertices read so far.
std::vector<std::size_t> readFace(std::istringstream& fields, std::size_t vertexCount, int lineNumber) {
    std::vector<std::size_t> corners;
    std::string corner;
    while (fields >> corner) {
        long index = readIndex(corner, lineNumber);
        long position = index > 0 ? index - 1 : static_cast<long>(vertexCount) + index;
        if (position < 0 || position >= static_cast<long>(vertexCount)) {
            throw lineError(lineNumber, "index " + std::to_string(index) + " names no vertex");
        }
        corners.push_back(static_cast<std::size_t>(position));
    }
    if (corners.size() < 3) {
        throw lineError(lineNumber, "a face needs at least 3 vertices");
    }
    return corners;
}

} // namespace

std::vector<TriangleCorners> ObjLoader::load(std::istream& in, std::ostream& warnings) {
    std::vector<Vector> vertices;
    std::vector<TriangleCorners> triangles;

    std::string line;
    int lineNumber = 0;
    while (std::getline(in, line)) {
        ++lineNumber;
        std::istringstream fields(line);
        std::string keyword;
        if (!(fields >> keyword) || keyword[0] == '#') {
            continue;
        }

        if (keyword == "v") {
            vertices.push_back(readVertex(fields, lineNumber));
        } else if (keyword == "f") {
            std::vector<std::size_t> corners = readFace(fields, vertices.size(), lineNumber);
            for (std::size_t i = 1; i + 1 < corners.size(); ++i) {
                triangles.push_back({vertices[corners[0]], vertices[corners[i]], vertices[corners[i + 1]]});
            }
        } else if (!isSilentlyIgnored(keyword)) {
            warnings << "warning: OBJ line " << lineNumber << ": \"" << keyword << "\" ignored\n";
        }
    }

    return triangles;
}

std::vector<TriangleCorners> ObjLoader::loadFile(const std::string& path, std::ostream& warnings) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot read the model " + path);
    }
    try {
        return load(file, warnings);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(path + ": " + error.what());
    }
}
