#include "geometry/triangle.h"
#include <cmath>

using math::Vector;

Triangle::Triangle(const Vector& a, const Vector& b, const Vector& c, const Material& material)
    : _a(a),
      _b(b),
      _c(c),
      _normal((b - a).cross(c - a).normalised()),
      _material(material) {}

std::optional<Hit> Triangle::hit(const Ray& ray) const {
    constexpr double epsilon = 1e-9;

    Vector e1 = _b - _a;
    Vector e2 = _c - _a;

    Vector p = ray.direction().cross(e2);
    double det = e1.dot(p);
    if (std::abs(det) < epsilon) {
        return std::nullopt;
    }

    double invDet = 1.0 / det;
    Vector s = ray.origin() - _a;
    double u = invDet * s.dot(p);
    if (u < 0.0 || u > 1.0) {
        return std::nullopt;
    }

    Vector q = s.cross(e1);
    double v = invDet * ray.direction().dot(q);
    if (v < 0.0 || u + v > 1.0) {
        return std::nullopt;
    }

    double t = invDet * e2.dot(q);
    if (t <= 0.0) {
        return std::nullopt;
    }

    Vector hitPoint = ray.at(t);
    return Hit{t, hitPoint, _normal, _material};
}
