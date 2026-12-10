#include "model/mesh.h"

#include <algorithm>
#include <limits>
#include <utility>

using math::Vector;

namespace {

Vector componentMin(const Vector& u, const Vector& v) {
    return Vector(std::min(u.x(), v.x()), std::min(u.y(), v.y()), std::min(u.z(), v.z()));
}

Vector componentMax(const Vector& u, const Vector& v) {
    return Vector(std::max(u.x(), v.x()), std::max(u.y(), v.y()), std::max(u.z(), v.z()));
}

// Narrows [tNear, tFar] to the part of the ray inside the slab low <= origin + t * direction <= high.
// Returns false when nothing is left.
bool clipToSlab(double origin, double direction, double low, double high, double& tNear, double& tFar) {
    if (direction == 0.0) {
        return origin >= low && origin <= high;
    }
    double t1 = (low - origin) / direction;
    double t2 = (high - origin) / direction;
    if (t1 > t2) {
        std::swap(t1, t2);
    }
    tNear = std::max(tNear, t1);
    tFar = std::min(tFar, t2);
    return tNear <= tFar;
}

} // namespace

Mesh::Mesh(const std::vector<TriangleCorners>& corners, const Vector& position, const Material& material)
    : _boxMin(position), _boxMax(position) {
    constexpr double infinity = std::numeric_limits<double>::infinity();
    if (!corners.empty()) {
        _boxMin = Vector(infinity, infinity, infinity);
        _boxMax = Vector(-infinity, -infinity, -infinity);
    }

    _triangles.reserve(corners.size());
    for (const TriangleCorners& corner : corners) {
        Vector a = position + corner.a;
        Vector b = position + corner.b;
        Vector c = position + corner.c;
        _triangles.emplace_back(a, b, c, material);
        _boxMin = componentMin(_boxMin, componentMin(a, componentMin(b, c)));
        _boxMax = componentMax(_boxMax, componentMax(a, componentMax(b, c)));
    }
}

std::size_t Mesh::triangleCount() const {
    return _triangles.size();
}

bool Mesh::boxIsHitBy(const Ray& ray) const {
    const Vector& o = ray.origin();
    const Vector& d = ray.direction();
    double tNear = -std::numeric_limits<double>::infinity();
    double tFar = std::numeric_limits<double>::infinity();
    return clipToSlab(o.x(), d.x(), _boxMin.x(), _boxMax.x(), tNear, tFar) &&
           clipToSlab(o.y(), d.y(), _boxMin.y(), _boxMax.y(), tNear, tFar) &&
           clipToSlab(o.z(), d.z(), _boxMin.z(), _boxMax.z(), tNear, tFar) &&
           tFar >= 0.0;
}

std::optional<Hit> Mesh::hit(const Ray& ray) const {
    if (_triangles.empty() || !boxIsHitBy(ray)) {
        return std::nullopt;
    }

    std::optional<Hit> nearest;
    for (const Triangle& triangle : _triangles) {
        std::optional<Hit> current = triangle.hit(ray);
        if (current.has_value() && (!nearest.has_value() || current->t < nearest->t)) {
            nearest = current;
        }
    }
    return nearest;
}
