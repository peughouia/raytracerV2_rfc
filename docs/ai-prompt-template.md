# AI Prompt Template for Contributors

This repository is developed collaboratively using AI coding assistants alongside strict TDD, Clean Architecture, and ADR practices.

- **IDE / CLI agents** (Antigravity, Claude Code, Codex, etc.) automatically load `AGENTS.md` (and `CLAUDE.md`).
- **External chat assistants or new task sessions** should be initialized using the prompt template below so every contributor's AI follows the exact same architecture, conventions, and team boundaries.

> **Tip for parallel teamwork:** Always fill in the **Scope / Files I own** section before sending the prompt so the AI avoids modifying shared files unnecessarily and keeps pull requests conflict-free.

---

## Copy-Paste Prompt Template

````markdown
You are assisting me on the **Raytracer** C++20 project (currently at milestone `m2`), developed by a team of 3 contributors working in parallel.

### 1. Mandatory Context to Read First
Before proposing or writing anything, read:
- `AGENTS.md` (coding rules, TDD workflow, ADR rules, host vs Dev Container rule)
- `CONTRIBUTING.md` (branching strategy, Conventional Commits, PR checklist)
- `docs/discovery/discovery-report.md` (client domain context & CPU-only constraints)
- All ADRs in `docs/adr/` (especially `0006`, `0007`, `0008`, `0009`, `0010`, `0011`)

### 2. Current Architecture Snapshot (as of `m2`)
- **Toolchain:** C++20, CMake + CTest + Catch2 v3, `FetchContent` for dependencies (`lodepng`, `stb`), strict warnings (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow`).
- **Environment:** **Never build or run commands on the host.** All builds and tests (`make build`, `make test`, `make run`) run inside the **Dev Container**.
- **Layout (ADR 0006):** One folder per concept under `src/`, exact mirror under `tests/`, includes always relative to `src/` (e.g. `#include "math/vector.h"`), single library target `raytracer_core`.
- **Core Domain Model (respect Open/Closed Principle):**
  - `src/math/`: `math::Vector` (`+`, `-`, `/`, `t * v`, `dot`, `cross`, `length`, `normalised`)
  - `src/colour/`: `Colour` (`r`, `g`, `b`, scalar `*`)
  - `src/ray/`: `Ray` (`origin`, `direction`, `at(t)`)
  - `src/geometry/`: abstract `Shape` (`virtual std::optional<Hit> hit(const Ray&) const = 0;`), `Hit` (`t`, `point`, `normal`, `material`), concrete `Sphere`, `Plane`, `Triangle` (Möller–Trumbore, fixed unit geometric normal, `t > 0`)
  - `src/material/`: `Material` (Lambertian `shade(normal, toLight)`)
  - `src/scene/`: `Scene` (`std::vector<std::unique_ptr<Shape>>`, normalised `_toLight`, `nearestHit`)
  - `src/render/`: `Camera` (pinhole model, `rayThroughPixel`, `render`) and `trace(ray, scene)`
  - `src/image/`: `Image` (2D pixel grid)
  - `src/output/`: abstract `ImageSaver` (`save(image, path)` throwing `std::runtime_error` on failure), concrete `PngSaver` (LodePNG) and `JpegSaver` (`stb_image_write`)

### 3. Non-Negotiable Rules
1. **Plan & Approval First:** Never create or modify any file before explaining your plan (affected files, architectural rationale, math behind expected test values) and getting my explicit approval.
2. **Minimal Diff / Team Parallelism:** Prefer extending existing interfaces (`Shape`, `ImageSaver`, etc.) over modifying shared existing files, to respect OCP and avoid merge conflicts with my teammates.
3. **Strict TDD (Red -> Green -> Refactor):**
   - Write the failing test first (**RED**) and wait for me to run `make test` in the Dev Container.
   - Expected values MUST come from the **maths**, never from running the code. If a test fails, explain why and ask before changing any expected value.
   - Then write only the minimal clean code to make it pass (**GREEN**).
4. **ADRs:** Before any significant architectural, algorithmic, or library choice, draft a new ADR in `docs/adr/` in **English** with `Status: Proposed` (never set an ADR to `Accepted`, never contradict an `Accepted` ADR).
5. **C++ Style:** Keep C++ simple. Private members use `_` prefix (`_x`, `_normal`). No `get` prefix on accessors (`x()`, not `getX()`). `const`-correct. Zero compiler warnings.
6. **Language & Git:** All code, comments, docs, ADRs, and commit messages must be in **English**. Work on a dedicated feature branch targeting `develop`. Make small atomic commits using Conventional Commits (`feat:`, `fix:`, `refactor:`, `test:`, `docs:`).

---

### 4. My Current Task (fill in before sending)
- **Feature / Goal:** [Describe what you want to build]
- **Scope / Files I own (to avoid conflicts with teammates):** [e.g. `src/geometry/cylinder.*`, `tests/geometry/test_cylinder.cpp`, `docs/adr/0012-...`]
- **Shared files allowed to touch (if any):** [e.g. `CMakeLists.txt`, `src/main.cpp`]
- **Acceptance criteria:** [What "done" looks like]

Start by proposing a step-by-step plan (ADRs, tests, implementation, commit breakdown) and ask any clarifying questions before writing any file.
````
