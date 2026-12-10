#pragma once

#include "colour/colour.h"
#include "math/vector.h"

class Material {
public:
    // reflectivity: 0, not polished at all, to 1, a perfect mirror (RFC part 01).
    explicit Material(const Colour& colour, double reflectivity = 0.0);
    virtual ~Material() = default;

    const Colour& colour() const;
    double reflectivity() const;

    // Expects normal and toLight to be unit vectors.
    Colour shade(const math::Vector& normal, const math::Vector& toLight) const;

private:
    Colour _colour;
    double _reflectivity;
};
