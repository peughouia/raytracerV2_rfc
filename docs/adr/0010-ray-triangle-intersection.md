# 10. Use the Möller–Trumbore Algorithm for Ray–Triangle Intersection

## Context

Partner animation studios model their 3D sets as triangle meshes. As the first step toward rendering full meshes, our ray tracer must support a `Triangle` shape defined by three corner points (`A`, `B`, `C`) and a `Material`, implementing the existing `Shape` interface without modifying `Scene`, `Camera`, `trace`, or existing shapes (see `docs/adr/0009-scene-and-polymorphic-shapes.md`).

We compared two standard algorithms for ray–triangle intersection (as documented on Scratchapixel):

1. **Geometric solution (supporting plane intersection + inside–outside edge test):**
   - Intersects the ray with the plane defined by the triangle (like `Plane`), then tests whether the hit point lies on the inside of all three edges (`AB`, `BC`, `CA`) using cross products and dot products with the triangle normal.
   - *Pros:* Conceptually straightforward and closely mirrors `Plane`.
   - *Cons:* Performs more operations per ray, computes the full plane intersection point before rejecting rays that miss the triangle, and does not directly produce barycentric coordinates.

2. **Möller–Trumbore algorithm (1997):**
   - Expresses any point inside the triangle in barycentric coordinates $P(u, v) = (1 - u - v)A + uB + vC$ (with $u \ge 0$, $v \ge 0$, $u + v \le 1$) and solves $O + tD = P(u, v)$ directly using edge vectors $e_1 = B - A$, $e_2 = C - A$, and cross/dot products via Cramer's rule.
   - *Pros:* Fast with early exits when $u$ or $v$ falls outside $[0, 1]$, minimal memory footprint (no separate plane equation required), industry standard for large triangle meshes, and directly produces barycentric coordinates $(u, v)$ useful for future features (vertex normal interpolation, UV texture mapping).
   - *Cons:* Slightly less geometric at first glance and requires an epsilon threshold to safely reject rays parallel to the triangle.

## Decision

We will implement `Triangle` in `src/geometry/` (inheriting from `Shape`) using the **Möller–Trumbore algorithm**:

1. **Geometry & Normal Convention:**
   - A `Triangle` stores its three vertices (`_a`, `_b`, `_c`), a precomputed unit geometric normal `_normal`, and its `Material` (`_material`).
   - Edge vectors are $e_1 = B - A$ and $e_2 = C - A$.
   - The geometric normal is fixed at construction via the right-hand rule: $\mathbf{n} = (e_1 \times e_2).\text{normalised()}$. This matches the fixed-normal convention already used by `Plane` and `Sphere` and follows standard 3D mesh winding-order conventions.

2. **Intersection Algorithm (`Triangle::hit`):**
   - Compute $p = D \times e_2$ and determinant $\det = e_1 \cdot p$.
   - Reject rays parallel to the triangle when $|\det| < \varepsilon$ ($\varepsilon = 10^{-9}$).
   - **Double-sided (no back-face culling):** accept both positive and negative determinants (consistent with `Plane::hit`).
   - Compute $u = \frac{1}{\det} (s \cdot p)$ with $s = O - A$; reject if $u < 0$ or $u > 1$.
   - Compute $q = s \times e_1$ and $v = \frac{1}{\det} (D \cdot q)$; reject if $v < 0$ or $u + v > 1$.
   - Compute $t = \frac{1}{\det} (e_2 \cdot q)$; reject if $t \le 0$ (behind or at the ray origin).
   - Return `Hit{t, ray.at(t), _normal, _material}`.

3. **Vector Prerequisite:**
   - Add `Vector::cross(const Vector& other) const` to `src/math/vector.h` and `src/math/vector.cpp`.

## Status

Proposed

## Consequences

- **Open/Closed Principle preserved:** Adding `Triangle` requires zero changes to `Scene`, `Camera`, `trace`, `Hit`, `Material`, `Sphere`, or `Plane`.
- **Mesh-ready foundation:** Möller–Trumbore scales naturally to upcoming triangle meshes and already computes barycentric coordinates $(u, v)$ needed for future smooth shading or texturing.
- **Consistent normal behavior:** Fixed winding-order normals align with `Plane`, `Sphere`, and standard 3D authoring tools.
- **Downsides:**
  - Single standalone triangles whose vertices are listed in the reverse winding order will face away from the light and shade black until their vertex order is corrected.
  - Degenerate triangles (collinear vertices where $e_1 \times e_2 = 0$) are not explicitly guarded at construction time.

## What We Deliberately Left Out For Now

1. **Back-face culling:**
   - *Why left out:* Keeping triangles double-sided matches `Plane` and avoids hiding single triangles during early scene authoring.
   - *When it becomes worth it:* When rendering closed solid meshes where culling back faces improves performance.
2. **Per-vertex normals (Phong shading) & UV coordinates:**
   - *Why left out:* Current milestone renders flat-shaded triangles with Lambertian `Material`.
   - *When it becomes worth it:* When partner studios export smooth-shaded meshes and textured assets.
3. **Acceleration structures (BVH):**
   - *Why left out:* Linear intersection over a few shapes is simple and fast enough for M2.
   - *When it becomes worth it:* When full multi-thousand-triangle meshes are imported.

## References

- Tomas Möller & Ben Trumbore (1997), *Fast, Minimum Storage Ray-Triangle Intersection*, Journal of Graphics Tools.
- Scratchapixel — [Ray-Triangle Intersection: Geometric Solution](https://www.scratchapixel.com/lessons/3d-basic-rendering/ray-tracing-rendering-a-triangle/ray-triangle-intersection-geometric-solution.html)
- Scratchapixel — [Möller-Trumbore algorithm](https://www.scratchapixel.com/lessons/3d-basic-rendering/ray-tracing-rendering-a-triangle/moller-trumbore-ray-triangle-intersection.html)
