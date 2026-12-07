#include <catch2/catch_test_macros.hpp>
#include "output/jpeg_saver.h"
#include "output/image_saver.h"
#include "image/image.h"
#include "colour/colour.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>

TEST_CASE("JpegSaver saves image as JPEG", "[output][jpeg_saver]") {
    constexpr int imageWidth = 32;
    constexpr int imageHeight = 16;
    constexpr int jpegTolerance = 5;

    Image image(imageWidth, imageHeight);
    for (int row = 0; row < imageHeight; ++row) {
        for (int col = 0; col < imageWidth; ++col) {
            if (col < 16) {
                image.setPixel(col, row, Colour(1.0, 0.5, 0.0));
            } else {
                image.setPixel(col, row, Colour(0.0, 0.0, 1.0));
            }
        }
    }

    const std::string path = "test_output.jpg";

    JpegSaver jpegSaver;
    const ImageSaver& saver = jpegSaver;
    saver.save(image, path);

    unsigned char header[2] = {0, 0};
    {
        std::ifstream file(path, std::ios::binary);
        REQUIRE(file.is_open());
        file.read(reinterpret_cast<char*>(header), 2);
        REQUIRE(file.good());
    }
    REQUIRE(header[0] == 0xFF);
    REQUIRE(header[1] == 0xD8);

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 3);

    std::remove(path.c_str());

    REQUIRE(pixels != nullptr);
    REQUIRE(width == imageWidth);
    REQUIRE(height == imageHeight);

    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            if (col == 15 || col == 16) {
                continue; // 4:2:0 bilinear chroma upsampling blends across the 16x16 MCU seam.
            }
            std::size_t idx = static_cast<std::size_t>((row * width + col) * 3);
            int expectedR = (col < 16) ? 255 : 0;
            int expectedG = (col < 16) ? 128 : 0;
            int expectedB = (col < 16) ? 0 : 255;

            REQUIRE(std::abs(static_cast<int>(pixels[idx]) - expectedR) <= jpegTolerance);
            REQUIRE(std::abs(static_cast<int>(pixels[idx + 1]) - expectedG) <= jpegTolerance);
            REQUIRE(std::abs(static_cast<int>(pixels[idx + 2]) - expectedB) <= jpegTolerance);
        }
    }

    stbi_image_free(pixels);
}

TEST_CASE("JpegSaver throws on invalid output path", "[output][jpeg_saver]") {
    Image image(2, 2);
    JpegSaver saver;

    REQUIRE_THROWS_AS(saver.save(image, "nonexistent_dir/test_output.jpg"), std::runtime_error);
}
