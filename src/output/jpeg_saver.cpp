#include "output/jpeg_saver.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include "colour/to_byte.h"
#include <stdexcept>
#include <vector>

JpegSaver::JpegSaver(int quality) : _quality(quality) {}

void JpegSaver::save(const Image& image, const std::string& path) const {
    std::vector<unsigned char> bytes;
    bytes.reserve(static_cast<std::size_t>(image.width() * image.height() * 3));

    for (int row = 0; row < image.height(); ++row) {
        for (int col = 0; col < image.width(); ++col) {
            Colour c = image.pixel(col, row);
            bytes.push_back(toByte(c.r()));
            bytes.push_back(toByte(c.g()));
            bytes.push_back(toByte(c.b()));
        }
    }

    int result = stbi_write_jpg(
        path.c_str(),
        image.width(),
        image.height(),
        3,
        bytes.data(),
        _quality
    );

    if (result == 0) {
        throw std::runtime_error("Failed to write JPEG image: " + path);
    }
}
