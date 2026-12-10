#include "render/camera.h"
#include "render/trace.h"

using math::Vector;

Camera::Camera(const Vector& eye, const Vector& screenCentre, double screenWidth)
    : _eye(eye), _screenCentre(screenCentre), _screenWidth(screenWidth) {}

Ray Camera::rayThroughPixel(int column, int row, int width, int height) const {
    // RFC part 01, camera: the screen is perpendicular to eye -> screenCentre and level,
    // its "up" towards +y. Axes are left-handed (x right, y up, z forward), so
    // right = y x forward and up = forward x right.
    // The scene loader refuses a camera that looks straight up or down.
    Vector forward = (_screenCentre - _eye).normalised();
    Vector right = Vector(0, 1, 0).cross(forward).normalised();
    Vector up = forward.cross(right);

    double pixelSize = _screenWidth / width;
    double x = (column + 0.5 - width / 2.0) * pixelSize;
    double y = (height / 2.0 - row - 0.5) * pixelSize;
    Vector pixelCentre = _screenCentre + x * right + y * up;
    return Ray(_eye, pixelCentre - _eye);
}

Image Camera::render(const Scene& scene, int width, int height) const {
    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            Ray ray = rayThroughPixel(column, row, width, height);
            image.setPixel(column, row, trace(ray, scene));
        }
    }
    return image;
}
