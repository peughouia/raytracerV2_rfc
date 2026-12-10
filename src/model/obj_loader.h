#pragma once

#include <istream>
#include <ostream>
#include <string>
#include <vector>
#include "math/vector.h"

// The three corners of one triangle of a model, in the model's own axes.
struct TriangleCorners {
    math::Vector a;
    math::Vector b;
    math::Vector c;
};

// Reads a model in OBJ format, as RFC part 01 defines it:
// - `v x y z` is a vertex (a fourth number is ignored);
// - `f` is a face; only the vertex index is used, in every form: i, i/t, i//n, i/t/n.
//   Indices start at 1; a negative index counts back from the last vertex read;
// - a face of more than 3 vertices is cut as a fan from its first vertex;
// - `#`, empty lines, vt, vn, o, g, s, mtllib and usemtl are ignored without a word;
// - any other line is ignored, with a warning written to `warnings`.
// Throws std::runtime_error, naming the line, for a face of fewer than 3 vertices,
// an index that names no vertex, or a line it cannot read.
class ObjLoader {
public:
    static std::vector<TriangleCorners> load(std::istream& in, std::ostream& warnings);
    static std::vector<TriangleCorners> loadFile(const std::string& path, std::ostream& warnings);
};
