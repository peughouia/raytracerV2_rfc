#include "render/trace.h"

Colour trace(const Ray& ray, const Scene& scene) {
    auto hit = scene.nearestHit(ray);
    if (hit.has_value()) {
        return hit->material.shade(hit->normal, scene.toLight());
    }
    // RFC part 02, section 2.1: the sky, exactly as written, neither lit nor shaded.
    return scene.background();
}
