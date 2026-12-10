# Raytracer Live Demo 2026

> **Context:** A team is developing a rendering engine (*ray tracer*) for a studio that produces animated films for children. Designers have already storyboarded and modeled the 3D scenes (based on triangles); what remains is rendering them. Our role is to understand the real needs and solve potential issues (see [docs/discovery/discovery-report.md](docs/discovery/discovery-report.md)).

---

## 1. Cross-Platform Compilation Strategy

To ensure seamless collaboration across contributor workstations (Windows, macOS Intel/Apple Silicon, and Linux) without environment mismatches or path friction, the project employs a **two-tier cross-platform strategy**:

```text
+--------------------------------------------------------------------------+
|  Tier 1 (Recommended): Dev Containers (Docker)                           |
|  - Identical toolchain: Ubuntu 24.04, GCC 14, Clang 18, CMake 3.28, GDB  |
|  - Supported in VS Code, Zed, and GitHub Codespaces                      |
+--------------------------------------------------------------------------+
                                    |
                                    v
+--------------------------------------------------------------------------+
|  Tier 2 (Native): Modern CMake 3.20+ (C++20)                             |
|  - Portable standard CMakeLists.txt and CMakePresets.json                |
|  - Works with GCC, Clang, and MSVC                                       |
+--------------------------------------------------------------------------+
```

### Why Dev Containers?
- **Zero "Works on my machine" issues:** Every contributor gets the exact same compiler version, standard library, and build tools.
- **Zero manual dependency installation:** CMake, Ninja, Catch2, LodePNG, stb, GDB, Valgrind, and `clang-format` are ready automatically.
- **Editor agnostic:** Works seamlessly with **VS Code** (Dev Containers extension) and **Zed** (container workflows).

---

## 2. Project Layout

Source files are organized with **one folder per concept** under `src/` and an exact mirror under `tests/` (see [ADR 0006](docs/adr/0006-folder-per-concept.md)):

```text
raytracer/
├── .devcontainer/              # Docker Dev Container setup (Ubuntu 24.04, GCC 14, CMake, Ninja)
├── .github/                    # GitHub Actions CI workflow + PR & Issue templates
├── .vscode/                    # Recommended extensions, debugger & Catch2 Test Adapter settings
├── docs/
│   ├── adr/                    # Architecture Decision Records (0001..0012)
│   ├── discovery/              # Client discovery report and domain analysis
│   └── ai-prompt-template.md   # Shared AI prompt template for teammates
├── src/
│   ├── colour/                 # Colour (RGB doubles) and toByte (colour to byte, RFC part 02)
│   ├── geometry/               # Shape interface, Hit, Sphere, Plane, Triangle (Möller–Trumbore)
│   ├── image/                  # 2D pixel grid (Image)
│   ├── light/                  # Light source model
│   ├── material/               # Material (Lambertian shading)
│   ├── math/                   # math::Vector (+, -, /, *, dot, cross, length, normalised)
│   ├── model/                  # ObjLoader (OBJ models) and Mesh (many triangles seen as one Shape)
│   ├── output/                 # ImageSaver interface, PngSaver (LodePNG), JpegSaver (stb)
│   ├── ray/                    # Ray (origin, direction, at(t))
│   ├── render/                 # Camera (pinhole model) and trace()
│   ├── scene/                  # Scene (shapes, sun, sky, nearestHit) and SceneLoader (scene files, RFC part 01)
│   └── main.cpp                # Entry point: renders a scene file to a PNG
├── scenes/                     # Scene files and their OBJ models (set-1: the client's first set)
├── tests/                      # Catch2 v3 unit tests mirroring src/
├── AGENTS.md                   # Coding, TDD, ADR, and AI agent guidelines
├── CLAUDE.md                   # Entry point pointing to AGENTS.md
├── CMakeLists.txt              # Modern CMake build definition (C++20, FetchContent deps)
├── CMakePresets.json           # Standard debug & release configuration presets
├── CONTRIBUTING.md             # Branch strategy, Conventional Commits, AI workflow
├── Makefile                    # Convenience shortcuts (make build / test / run / clean)
└── README.md                   # This documentation
```

---

## 3. Quickstart: First-Time Setup, Build & Run

### Step 0: Clone the Repository

```bash
git clone https://github.com/peughouia/raytracerV2_rfc.git
cd raytracer
```

*(Note: The first CMake configure step requires internet access to download Catch2, LodePNG, and stb automatically via `FetchContent`.)*

---

### Option A: VS Code Dev Containers (Recommended)

1. Install and start **Docker Desktop** (or Podman / Docker Engine).
2. Install the **Dev Containers** extension (`ms-vscode-remote.remote-containers`) in **VS Code**.
3. Open the cloned `raytracer/` folder in **VS Code**.
4. When prompted with *"Folder contains a Dev Container configuration file. Reopen in Container?"*, click **Reopen in Container** (or press `F1` / `Ctrl+Shift+P` / `Cmd+Shift+P` and run `Dev Containers: Reopen in Container`).
5. Wait for the container to build (first time only), then open the integrated terminal inside the container and run:
   ```bash
   make test    # Configures, builds, and runs the full Catch2 test suite
   make run     # Renders scenes/set-1/set.json to image.png (Release build)
   ```
   *(You can also press `Ctrl+Shift+B` to build or `F5` to launch `gdb`.)*

### Option B: Zed or Docker CLI

1. Build and enter the Dev Container from the project root:
   ```bash
   docker build -t raytracer-dev .devcontainer
   docker run -it --rm -v "$(pwd):/workspaces/raytracer" -w /workspaces/raytracer raytracer-dev bash
   ```
2. Inside the container:
   ```bash
   make test
   make run
   ```

### Option C: Native Host Compilation (Fallback without Docker)

If you have a local C++20 compiler (`g++`, `clang++`, or MSVC) and `cmake` (>= 3.20):

```bash
cmake -B build -S .
cmake --build build
ctest --test-dir build --output-on-failure
./build/bin/raytracer scenes/set-1/set.json image.png        # Linux / macOS
# .\build\bin\raytracer.exe scenes/set-1/set.json image.png  # Windows
```

### Option D: Convenience Makefile Shortcuts

Run these inside the Dev Container (or any Unix-like shell):

```bash
make build    # Configures CMake (Ninja if available) and compiles everything
make test     # Builds and runs all unit tests via CTest
make run      # Builds in Release (build-release/) and renders ARGS="scene.json out.png"
make clean    # Removes build directories
```

### Expected Output

1. **`make test`:** All unit tests compile with zero warnings and pass (`100% tests passed`).
2. **`make run`:** Renders the client's set-1 (`scenes/set-1/set.json`): a gold monkey's head between a teal ball and a red cube, on a grey floor, under a flat blue sky. It writes a `1920×1080` PNG, `image.png`, at the project root, and prints its name:
   ```text
   image.png
   ```
   To render another scene: `make run ARGS="path/to/scene.json out.png"`.
   *(Generated `.jpg` and `.png` renders are ignored by `.gitignore`.)*

---

## 4. Scene Files

The scene and the camera are read from a JSON file, in the format of the shared RFC, part 01 ([glassworks/raytracer-rfc](https://github.com/glassworks/raytracer-rfc)):

- `image` (width, height), `camera` (`eye`, `screenCentre`, `screenWidth`), `reflections`, `ambient`, `background` (the sky's colour), `sun.direction`, and `objects`: `sphere`, `plane` or `mesh`, each with a `material` (`colour`, `reflectivity`).
- A `mesh` reads an OBJ model whose path is relative to the scene file's folder. Its vertices are moved by `position`, with no rotation or scale.
- The loader refuses a wrong file before rendering and names the field and the reason, for example `scene refused: background.r: must be between 0 and 1`. It refuses unknown fields, a field written twice, colours outside 0 to 1, absolute paths and `..` in model paths.
- A file of a newer minor version, such as `"version": "1.3"`, is read; its unknown fields are ignored, with a warning.

Colours become bytes as part 02 says: clamped to 0..1, multiplied by 255, then truncated, never rounded. A ray that hits nothing gets the `background` colour exactly.

The JSON library is nlohmann/json ([ADR 0012](docs/adr/0012-read-scene-files-nlohmann-json.md)).

---

## 5. Test-Driven Development (TDD) with Catch2

### Why Catch2 v3?
- **Zero manual installation:** Automatically fetched and configured by CMake via `FetchContent`.
- **Human-readable assertions:** `REQUIRE(value == 42)` and floating-point matchers (`WithinAbs`).
- **Hierarchical `SECTION` blocks:** Cleanly share setup code across related test cases.
- **Fast and granular:** Run individual tests, specific tags, or the full suite.

### Running Tests

#### 1. Via CTest (standard runner)
```bash
ctest --test-dir build --output-on-failure
```

#### 2. Directly via the Catch2 binary
```bash
# Run all tests
./build/bin/raytracer_tests

# Run tests matching a specific tag
./build/bin/raytracer_tests "[vector]"
./build/bin/raytracer_tests "[triangle]"
./build/bin/raytracer_tests "[jpeg_saver]"
./build/bin/raytracer_tests "[scene]"
./build/bin/raytracer_tests "[loader]"

# List all test cases or tags
./build/bin/raytracer_tests --list-tests
./build/bin/raytracer_tests --list-tags
```

#### 3. Via VS Code Test Explorer
`.vscode/settings.json` pre-configures the Catch2 Test Adapter. Open the **Testing** tab (flask icon) in VS Code to run and debug individual test cases in one click.

---

## 6. Step-by-Step TDD Workflow

We follow the **Red-Green-Refactor** loop for all components (math, shapes, shading, output savers):

```text
       +---------------------------------------------+
       | 1. RED: Write a failing unit test first     |
       +---------------------------------------------+
                              |
                              v
       +---------------------------------------------+
       | 2. GREEN: Implement minimal working code    |
       +---------------------------------------------+
                              |
                              v
       +---------------------------------------------+
       | 3. REFACTOR: Improve design and clarity     |
       +---------------------------------------------+
                              |
                              +---> (Loop back to 1)
```

Expected values in tests must always be derived from the **maths**, never copied from running the code.

---

## 7. Code Quality & Formatting

- **Formatter:** `clang-format` is pre-configured (`.clang-format`); VS Code formats automatically on save inside the Dev Container.
- **Compiler Warnings:** Strict warnings are enabled (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow` on GCC/Clang, `/W4 /permissive-` on MSVC). Fix warnings immediately.
- **Coding Conventions:** Private members use a leading underscore (`_x`, `_normal`); accessors omit the `get` prefix (`x()`, not `getX()`). See [AGENTS.md](AGENTS.md).

---

## 8. Contributing, AI Workflow & Governance

Before contributing, please review:
- **Contributing Guide:** [CONTRIBUTING.md](CONTRIBUTING.md) (branch strategy targeting `develop`, Conventional Commits, TDD workflow, AI guidelines).
- **Agent & Team Rules:** [AGENTS.md](AGENTS.md) and the shared team prompt template in [docs/ai-prompt-template.md](docs/ai-prompt-template.md).
- **Architecture Decisions:** [docs/adr/](docs/adr/) — read existing ADRs before changing tools, dependencies, or core design.
- **Code of Conduct:** [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md).
- **Issue & PR Templates:** [.github/](.github/).
- **Continuous Integration:** Automated build and test runs via GitHub Actions ([.github/workflows/ci.yml](.github/workflows/ci.yml)) inside the Dev Container.

---

## 9. License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.
