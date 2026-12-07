#pragma once

#include <optional>
#include "math/vector.h"
#include "ray/ray.h"
#include "material/material.h"
#include "geometry/shape.h"
#include "geometry/hit.h"

class Triangle : public Shape {
public:
    Triangle(const math::Vector& a, const math::Vector& b, const math::Vector& c, const Material& material);

    std::optional<Hit> hit(const Ray& ray) const override;

private:
    math::Vector _a;
    math::Vector _b;
    math::Vector _c;
    math::Vector _normal;
    Material _material;
};
