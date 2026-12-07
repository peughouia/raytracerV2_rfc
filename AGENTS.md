# Agent Guidelines

## Build, Run, and Test Commands

- **Configure & Build:**
  ```bash
  cmake -B build -S .
  cmake --build build
  ```
  *(or `make build`)*

- **Run:**
  ```bash
  ./build/bin/raytracer       # Linux / macOS
  .\build\bin\raytracer.exe   # Windows
  ```
  *(or `make run`)*

- **Test:**
  ```bash
  ctest --test-dir build --output-on-failure
  ```
  *(or `make test`, or direct binary `./build/bin/raytracer_tests`)*

## How We Work

- **Plan Before Writing:** Explain the plan, architectural rationale, and mathematically derived test expectations first, and wait for approval before creating or editing files.
- **TDD:** Write a failing test first, then only enough code to make it pass.
- **Expected Values:** Expected values come from the maths, not from running the code. If a test fails, ask me before changing what it expects.
- **Scope & Minimal Diff:** One small step at a time, only what I ask for. Prefer extending existing interfaces (OCP) over modifying shared files to minimize merge conflicts across contributors.
- **Simplicity:** Keep the C++ simple: no advanced features unless I ask.
- **Language:** All code, comments, documentation, ADRs, and commit messages must be written in English.
- **Host vs Container:** Don't build or run anything on the host: the commands run in the dev container.

## Contribution and Workflow Rules

- **Contribution Guide:** Follow all instructions in [CONTRIBUTING.md](CONTRIBUTING.md).
- **Target Branch:** All pull requests and changes must target the `develop` branch. Only project owners merge `develop` into `main` after validation.
- **Commit Messages:** Must follow the Conventional Commits specification (`feat:`, `fix:`, `refactor:`, `test:`, `docs:`).
- **Code of Conduct:** Adhere to [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md).
- **License:** Project is licensed under the MIT License, see [LICENSE](LICENSE).
- **Source Layout:** New classes go in the folder of their concept, and their tests in the matching folder under tests/.

## Coding Style Guidelines

- **Private Member Variables:** All private variables must have an underscore (`_`) prefix (e.g., `_x`, `_y`, `_z`).
- **No "get" Prefix:** Do not use the `get` prefix for accessor functions; it is redundant (e.g., use `x()`, `y()`, `z()` rather than `getX()`, `getY()`, `getZ()`).

## Architecture Decision Records (ADRs)

- Our architecture decisions are in `docs/adr/`: read them before changing the build, the tools, or the test setup.
- Never go against an accepted ADR: to change a decision, write a new ADR with status `Proposed` and ask me.
- Never set an ADR to `Accepted`.

## Architecture Snapshot (as of `m2`)

- **Core Library:** Single CMake library target `raytracer_core` (C++20, strict warnings, dependencies via `FetchContent`: Catch2, LodePNG, stb).
- **Layout:** One folder per concept under `src/` with an exact mirror under `tests/`; includes always relative to `src/`.
- **Extension Points (OCP):**
  - `Shape` (`src/geometry/shape.h`): `virtual std::optional<Hit> hit(const Ray&) const = 0;` — implemented by `Sphere`, `Plane`, `Triangle` (fixed unit geometric normal, `t > 0`).
  - `ImageSaver` (`src/output/image_saver.h`): `virtual void save(const Image&, const std::string&) const = 0;` (throws `std::runtime_error` on failure) — implemented by `PngSaver` and `JpegSaver`.
- **Render Pipeline:** `Camera` (pinhole) -> `trace(ray, scene)` -> `Scene::nearestHit(ray)` -> `Material::shade(normal, toLight)` (Lambert) -> `Image` -> `ImageSaver`.
- **Contributor AI Prompt:** See `docs/ai-prompt-template.md` for the shared team prompt template.
