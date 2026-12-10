# 12. Read Scene Files with nlohmann/json

## Context

The client wants the scene and the camera read from a file, not written in `main`. The shared RFC (`glassworks/raytracer-rfc`, part 01, "Scene format") fixes that file: JSON (RFC 8259), UTF-8, every field typed and ranged, unknown fields refused, and a field repeated in the same object refused. Part 01 warns that many JSON libraries keep one copy of a repeated field without a word, so a reader must check for it itself if its library doesn't.

Writing a JSON parser ourselves would mean testing number, string and escape rules that libraries already get right. We compared:

- **RapidJSON**: very fast, SAX and DOM APIs, header-only. Verbose API (allocators, `GenericValue`), last release in 2016, and it keeps duplicate keys silently.
- **simdjson**: the fastest parser, but a read-only "On Demand" API whose values must be consumed in order, and a heavier build. Speed does not matter here: a scene file is a few kilobytes, read once per render.
- **Boost.JSON**: well designed, but pulls in Boost, which our dev container doesn't install.
- **nlohmann/json** (`https://github.com/nlohmann/json`): MIT, header-only, no dependency, the most used C++ JSON library, with an STL-like API (`at`, `contains`, `is_number`, `items`). Its `parse` takes a callback that sees every key as it is read, so it can detect a repeated field before its DOM drops one copy.

## Decision

We will use nlohmann/json, version 3.11.3, to read scene files:

- It is downloaded by CMake with `FetchContent`, from the release archive `json.tar.xz` (pinned by version and SHA-256), following the same pattern as Catch2, LodePNG and stb.
- Its headers are exposed as `SYSTEM` includes, so its code does not trip our strict warning flags.
- Only `src/scene/` includes it: `scene_fields` reads and checks the values, `scene_loader.cpp` builds the scene from them. The public header `scene/scene_loader.h` does not include it, so the rest of the code sees our own types (`Scene`, `Camera`, `Material`), never a `nlohmann::json`.
- A repeated field is detected with the parse callback (one set of seen keys per open object), as part 01 requires.
- Numbers are read as doubles; a field part 01 defines as an integer is checked to hold a whole number, so `1920.0` is accepted like `1920`.

## Status

Proposed

## Consequences

- The scene loader stays short and readable, and the parser itself is not ours to test.
- Swapping the library later touches the two files of `src/scene/` that include it.
- The first configure downloads one more archive; once built, nothing is downloaded, as the client's farm requires.
- Compile time grows a little for the two files that include the header.
