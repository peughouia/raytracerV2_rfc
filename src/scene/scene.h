#pragma once

#include <vector>
#include <memory>
#include <optional>
#include "math/vector.h"
#include "colour/colour.h"
#include "ray/ray.h"
#include "geometry/shape.h"
#include "geometry/hit.h"

class Scene {
public:
    // background: the sky, the colour of a ray that hits nothing (RFC part 02, section 2.1).
    explicit Scene(const math::Vector& toLight, const Colour& background = Colour(0, 0, 0));

    const math::Vector& toLight() const;
    const Colour& background() const;

    void add(std::unique_ptr<Shape> shape);
    std::optional<Hit> nearestHit(const Ray& ray) const;

private:
    math::Vector _toLight;
    Colour _background;
    std::vector<std::unique_ptr<Shape>> _shapes;
};
