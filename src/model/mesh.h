#pragma once

#include <optional>
#include <vector>
#include "geometry/shape.h"
#include "geometry/triangle.h"
#include "material/material.h"
#include "math/vector.h"
#include "model/obj_loader.h"

// A model made of many triangles, seen by the scene as one Shape (Composite pattern).
// RFC part 01: every vertex is placed at position + vertex; no rotation, no scale;
// every triangle gets the mesh's material.
// An axis-aligned box around all its triangles lets a ray that misses the model
// skip every triangle test.
class Mesh : public Shape {
public:
    Mesh(const std::vector<TriangleCorners>& corners, const math::Vector& position, const Material& material);

    std::size_t triangleCount() const;

    std::optional<Hit> hit(const Ray& ray) const override;

private:
    bool boxIsHitBy(const Ray& ray) const;

    std::vector<Triangle> _triangles;
    math::Vector _boxMin;
    math::Vector _boxMax;
};
