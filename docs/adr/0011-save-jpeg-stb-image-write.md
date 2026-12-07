# 11. Save Images as JPEG using stb_image_write

## Context

The studio's screening-room preview tool only opens JPEG files, so the ray tracer must be able to export rendered images in JPEG format in addition to PNG (see `docs/adr/0007-save-png-lodepng.md`). JPEG encoding relies on color-space conversion (RGB to YCbCr), discrete cosine transform (DCT), quantization, and Huffman coding, so we use an existing library rather than implementing an encoder from scratch.

The options we compared:
- **libjpeg-turbo**: industry-standard and very fast, but it is a system C dependency not installed in our Dev Container and exposes a verbose C API (`setjmp`/error manager structs).
- **TooJpeg**: a compact single-file C++ JPEG encoder, but less widely adopted and provides no companion JPEG decoder for round-trip unit testing.
- **Writing JPEG ourselves**: no external library, but high algorithmic complexity and high risk of subtle visual artifacts.
- **stb_image_write** (from `https://github.com/nothings/stb`): already evaluated during our PNG library comparison in ADR 0007; single-header (`stb_image_write.h`), Public Domain / MIT dual-licensed, zero external dependencies, supports JPEG writing via `stbi_write_jpg`, and the same repository ships `stb_image.h` for decoding JPEG files in our test suite.

## Decision

We will use `stb_image_write` (from `https://github.com/nothings/stb`) to save images as JPEG:
- It will be downloaded by CMake using `FetchContent`, following the same pattern as Catch2 and LodePNG.
- It will be pinned to commit `6b5799bae8a1fe3792691ef4b72ae26434c3e799` because the repository uses a rolling release model without version tags.
- Its headers will be exposed as `SYSTEM` includes in CMake so third-party warnings do not interfere with our strict project warning flags (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow`).
- Only `src/output/jpeg_saver.cpp` will use `stb_image_write.h`, behind our existing `ImageSaver` interface (`JpegSaver : public ImageSaver`), requiring zero changes to `Image`, `Camera`, `Scene`, or `PngSaver`.
- `JpegSaver` will default to a JPEG quality of `90` (configurable via `explicit JpegSaver(int quality = 90)`) and throw `std::runtime_error` if writing fails, honoring the `ImageSaver::save` contract.
- `tests/output/test_jpeg_saver.cpp` may use `stb_image.h` from the same `stb` repository to decode written JPEG files and verify dimensions and pixel colors.

## Status

Proposed

## Consequences

- Screening-room preview tools can open our JPEG output directly.
- **Open/Closed Principle preserved:** Adding JPEG output requires creating one new `ImageSaver` subclass without modifying existing image or PNG code.
- Zero manual dependency installation: CMake fetches `stb` automatically via `FetchContent`.
- **Downsides:**
  - `stb_image_write` uses a C-style API with raw pointers (`const void* data`), encapsulated strictly inside `JpegSaver::save`.
  - JPEG is a lossy compression format, so round-trip pixel tests require an appropriate tolerance rather than exact byte equality.
  - Pinning to a commit hash is required due to the lack of official release tags, and initial CMake configuration requires network access.
