# Discovery report

## Problem statement

Struggling with poorly documented in-house tools and costly third-party licenses, the Los Angeles animation studio needs a reliable, high-performance, and extensible open-source 3D rendering engine to manage internally, reducing costs, dependencies, and delivery delays.

## Client interview summary

**Need:** The client requires an open-source visual rendering engine that is reliable, high-performance, and scalable. It must be capable of running on a CPU, producing artifact-free images, and integrating into the studio’s existing workflow. The codebase must be documented, tested, and maintainable by the in-house team, while also allowing partner studios to contribute.

### Context & pain points

> **Q (Tech-lead):** "Can you tell us about the last time you encountered an issue with your rendering system?"
>
> **A:** "Six months ago, a bug—manifesting as black dots and doubling the render time—could not be resolved internally. This forced the studio to purchase an expensive commercial solution, resulting in a three-week delay on a major production."

### Scope & artist workflow

> **Q (Tech-lead):** "What essential features do you expect from your new software?"
>
> **A:** "The engine must be scalable to accommodate future productions, with an initial scope focused on rendering spheres and planes."

> **Q (Tech-lead):** "How do your teams currently prepare and launch a render?"
>
> **A:** "Designers create their scenes in third-party software and export files to the rendering engine; no graphical user interface (GUI) is required for the engine itself."

### Hardware & performance constraints

> **Q (Tech-lead):** "What hardware infrastructure do you use, and what are your performance constraints?"
>
> **A:** "Rendering is performed exclusively on CPUs (without a dedicated GPU)—using workstations for previewing and a render farm of up to 100 machines for final output."

### Quality, reliability & maintainability

> **Q (Tech-lead):** "What are the most important criteria for determining whether our solution meets your expectations?"
>
> **A:** "The top priorities are reliability and image reproducibility (including the ability to easily diagnose and correct anomalies), followed by fast execution speeds to ensure designers’ workflows are not hindered."

> **Q (Tech-lead):** "How do you intend to maintain and evolve the software over the long term?"
>
> **A:** "The codebase must be clean, well-documented, and maintainable—both internally and by external partners—and accompanied by a user guide designed for artists."

### Conclusion

The main challenge is not merely producing 3D images, but ensuring a rendering process that is reliable, reproducible, and fast enough for professional use. Priority must be given to rendering quality, ease of error diagnosis, and maintainability. Furthermore, an extensible, open-source architecture should be designed to accommodate new features without unnecessarily increasing the complexity of the initial version.

### Open questions

- What extensibility mechanism is expected so partner studios can add or contribute their own features?
- Which operating systems and runtime environments need to be supported across artist workstations and the render farm?
- What technical criteria or automated checks should be used to validate that a rendered image is correct and artifact-free?
- What are the maximum acceptable render times for an artist preview and for a final production render?

## State of the art

| Solution       | Maker              | License                                              | Pricing (date checked)                                                                                                      | Capabilities                                                                                                                              | Sources                                                                                                        |
| -------------- | ------------------ | ---------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------- |
| Blender Cycles | Blender Foundation | Open source: Apache 2.0 for Cycles (Blender is GPL)  | Free (checked 2026-12-05)                                                                                                   | Path tracing, CPU/GPU rendering, realistic lighting, materials, and 3D object management                                                  | https://www.cycles-renderer.org/ ; https://www.blender.org/features/rendering/                                 |
| Arnold         | Autodesk           | Proprietary, subscription                            | $55/month or $430/year per individual seat; multi-user packs and Flex tokens also available (checked 2026-12-05)            | Monte Carlo ray tracing, CPU/GPU rendering, interactive preview, professional rendering for cinema and animation                          | https://www.autodesk.com/products/arnold/overview                                                              |
| RenderMan      | Pixar              | Proprietary, commercial license                      | $595/license + $250/year maintenance; free non-commercial version available (checked 2026-12-05)                            | Professional-grade film rendering, lighting management, XPU rendering, multi-GPU support, and integration with Maya, Houdini, and Blender | https://renderman.pixar.com/store                                                                              |

### Conclusion

While **Arnold** and **RenderMan** are proven industry standards for animation studios, their proprietary licensing models create significant recurring costs when scaled across a 100-machine CPU render farm and prevent the in-house team from inspecting or fixing rendering bugs directly. **Blender Cycles** removes licensing barriers under a permissive Apache 2.0 license, but it is a large, complex general-purpose renderer whose codebase carries a steep maintenance and debugging overhead for a team seeking full control and rapid anomaly diagnosis.

Consequently, building a focused, well-tested, open-source C++ ray tracer in-house—starting with a clean sphere-and-plane foundation—best matches the studio’s priorities: zero per-node farm licensing fees, deterministic CPU execution, transparent debugging, and a simple, documented architecture that internal engineers and partner studios can safely extend.

## What is ray tracing?

Ray tracing is a graphical rendering technique that involves simulating the behavior of light within a 3D scene. The engine casts rays from the camera through each pixel of the image to detect any objects they encounter. It then calculates the interactions between light and surfaces—such as shadows, reflections, transparency, and refraction. These calculations determine the final color of each pixel, resulting in the production of realistic images.

**Sources:**

- https://technav.ieee.org/topic/ray-tracing/
- https://raytracing.github.io/

## What is C++?

C++ is a general-purpose, compiled programming language focused on performance. It enables the development of fast applications while offering significant control over memory and hardware resources. It is particularly well-suited for system software, graphics engines, video games, and applications that require intensive computation. It supports multiple programming paradigms and allows for the construction of complex, scalable architectures.

### Programming paradigms

Programming paradigms are the overarching approaches used to structure code design. C++ supports several of them, allowing us to pick the right tool for each part of the ray tracer:

- **Procedural programming:** Organizing a program into functions that execute instructions in a specific order (useful for top-level orchestration and stateless utility calculations).
- **Object-oriented programming (OOP):** Organizing code around classes and objects that group together data and behaviors (well suited for encapsulating 3D primitives, cameras, materials, and scenes behind clean interfaces).
- **Functional programming:** Using pure functions, lambda expressions, and standard algorithms to process data without side effects (valuable for deterministic, repeatable shading and math computations).

### What to watch out for

- **Memory management:** C++ does not have a built-in garbage collector, so heap allocations must be released deterministically. Unmanaged memory leads to leaks—a major risk during long render-farm jobs. Relying on stack allocation, RAII, and smart pointers (`std::unique_ptr`) keeps ownership explicit and leak-free.
- **Pointers and references:** Raw pointers can be null, uninitialized, or unclear about who owns the memory. Passing inputs by `const` reference avoids expensive copies of vectors, rays, and scenes, while reserving smart pointers for polymorphic ownership reduces pointer bugs.
- **Object lifetime:** Every C++ object is created and destroyed at a strict point in time. Holding a reference or pointer to an object that has already been destroyed causes undefined behavior and crashes. Keeping value objects self-contained and giving clear, hierarchical ownership (such as the scene owning its shapes) prevents dangling references.
- **Concurrency:** CPU rendering naturally benefits from multi-threading across cores and farm nodes, but concurrent writes to shared state cause race conditions and non-reproducible images. Keeping scene geometry and materials immutable (`const`) during rendering ensures safe, deterministic parallelism.
- **Numerical precision:** Floating-point calculations (`float`/`double`) suffer from rounding errors. In ray tracing, naive equality checks fail and tiny inaccuracies at surface intersections cause visual artifacts such as *shadow acne* (dark specks on surfaces—similar to the studio’s past bug). Using `double` precision, epsilon offsets where needed, and tolerance-based unit tests guarantees reliable math.
- **Code quality:** Since the engine must be maintained internally and extended by partner studios, weak conventions quickly turn C++ codebases into unmaintainable legacy tools. Enforcing strict compiler warnings, automated formatting, unit testing (TDD), and modular design keeps defects visible early.

### Shaping the domain model

Based on the client’s initial scope, the ray tracer can be broken down into the following core domain concepts:

- **Scene:** Contains the 3D objects and lighting setup that make up the environment to render.
- **Camera:** Defines the viewpoint and projection plane, generating primary rays for each pixel.
- **Ray:** Represents a directed half-line defined by an origin point and a direction vector.
- **Sphere & Plane:** Represent the initial 3D geometric shapes and compute their intersections with a ray.
- **Material:** Defines the visual and optical properties of a surface (such as color and light response).
- **Hit:** Captures the information of a detected ray-object intersection (distance along the ray, 3D impact point, surface normal, and material).
- **Renderer:** Orchestrates ray casting, scene intersection queries, and shading calculations for every pixel.
- **Image:** Stores the resulting 2D grid of pixel colors and enables exporting the rendered output to an image file.

**Source:**

- https://raytracing.github.io/
