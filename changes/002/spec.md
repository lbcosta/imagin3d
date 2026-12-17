## Goal

Correct the specular reflection vector. `Scene::CalculateObjectLighting` computes `r = (n - l) * (2 * n.l)`; the correct reflection of the light direction `l` about the unit normal `n` is `r = 2 * (n.l) * n - l`. The wrong vector is not unit length and points the wrong way, so highlights have the wrong shape and place. The formula moves to a small function with no raylib dependency, so that `ctest` can check it numerically without opening a window.

Readings chosen where the intent leaves room:

- **What the numeric tests cover.** `CalculateObjectLighting` is private and `Scene.cpp` needs raylib, so the tests call the extracted function. Criteria 6 and 7 check by command that the scene uses it and that nothing else in the lighting changes.
- **"Only the specular term changes"** is checked on the source diff, not by comparing images, because rendering needs a window.
- **The light behind the surface (`n.l < 0`) gets no special case.** The intent asks only for the vector, so the function returns the plain formula. The specular term is still not gated on `n.l > 0`, as today.

Known effect for the approver: the materials in `Colors.h` have shininess 1 and specular colours up to 0.933, and colours are not clamped. With the correct vector, `ambient + diffuse + specular` can exceed 1 in bright areas, where the conversion to `unsigned char` may give wrong colours. Clamping is out of scope by the intent, so this change can make that existing bug more visible.

## Acceptance criteria

Criteria 1 to 4 are each proved by at least one test run by `ctest`. The tolerance is 1e-9 per component. Expected values are written out in the test, not computed with the function under test. `ReflectDirection(l, n)` is the new function (see Code seams).

1. `ReflectDirection(l, n)` returns these exact vectors:

   | Case | `l` | `n` | Expected |
   |---|---|---|---|
   | light along the normal | `(0,1,0)` | `(0,1,0)` | `(0,1,0)` |
   | oblique light | `(0.6,0.8,0)` | `(0,1,0)` | `(-0.6,0.8,0)` |
   | normal off the axes | `(0,0,1)` | `(2/3,2/3,1/3)` | `(4/9,4/9,-7/9)` |
   | grazing light | `(1,0,0)` | `(0,1,0)` | `(-1,0,0)` |
   | light behind the surface | `(0.6,-0.8,0)` | `(0,1,0)` | `(-0.6,-0.8,0)` |

   The old formula fails every row. The test must not rely on a case with `n.l = 0.5`, where the old and the correct formulas agree.
2. For at least 100 pairs of unit vectors `l` and `n`, generated deterministically and including pairs with `n.l < 0`, the result `r` satisfies:
   - `|r| = 1`;
   - `n.r = n.l`;
   - `(l + r) x n = (0,0,0)`.
3. For the same pairs, `ReflectDirection(l, n)` equals `ReflectDirection(l, n * -1.0)`: the result does not depend on which way the normal points.
4. The specular factor `pow(max(v.r, 0), s)`, computed in the test with `r = ReflectDirection(l, n)`, `l = (0.6,0.8,0)` and `n = (0,1,0)`, is:
   - `1` for `v = (-0.6,0.8,0)` and `s = 10`;
   - `0.8` for `v = (0,1,0)` and `s = 1`;
   - `0.64` for `v = (0,1,0)` and `s = 2`;
   - `0` for `v = (0.8,-0.6,0)` and `s = 1`.
5. The function and its test do not depend on raylib:
   - `g++ -std=c++23 -fsyntax-only src/lib/Lighting/Reflection.cpp` exits with 0;
   - `g++ -std=c++23 -MM src/lib/Lighting/Reflection.cpp tests/lighting_test.cpp` lists no path containing `raylib`;
   - the `lighting_test` target in `CMakeLists.txt` neither links raylib nor uses its include directories.
6. The scene uses the function:
   - `grep -cF "vec3 r = ReflectDirection(l, n);" src/lib/Scene/Scene.cpp` prints `1`;
   - `grep -rnF "(n - l)" src` finds nothing.
7. Nothing else in the existing code changes:
   - `git diff main --numstat -- src/lib/Scene/Scene.cpp` reports 2 lines added (the `#include` and the `r` line) and 1 removed (the old `r` line);
   - `git diff main --diff-filter=MDR --name-only -- src tests CMakeLists.txt` lists exactly `CMakeLists.txt` and `src/lib/Scene/Scene.cpp`.
8. Both commands exit with 0, and the first still builds the `imagin3d` executable:
   - `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j`
   - `ctest --test-dir build --output-on-failure --no-tests=error`, which runs both `camera_test` and `lighting_test`.

## Code seams

### New files

- **`src/lib/Lighting/Reflection.h` and `Reflection.cpp`**
  - One free function: `vec3 ReflectDirection(const vec3& l, const vec3& n);`, returning `n * (2.0 * n.dot(l)) - l`.
  - A short comment states the contract: `l` points from the surface to the light, and both vectors are unit length. Do not normalize or validate inside.
  - Include only `../Math/vec3.h`.
  - Do not name it `Reflect`: `Transformable::Reflect` (`src/lib/Transformable/Transformable.h:25`) is an unrelated geometric transformation.
- **`tests/lighting_test.cpp`**: a plain executable that returns non-zero on failure, in the style of `tests/camera_test.cpp` (the `CHECK` macro and `near` helpers, lines 7-20; `main`, lines 130-143).
  - Copy the small helpers instead of extracting a shared header, so that `camera_test.cpp` stays unchanged.
  - Do not use `assert()`: the gate builds in Release, where `NDEBUG` removes it.
  - Keep it outside `src/`, because the glob at `CMakeLists.txt:32` would pull its `main` into `imagin3d`.

### Files to change

- **`src/lib/Scene/Scene.cpp`**
  - Line 86, in `Scene::CalculateObjectLighting` (lines 67-98): replace `vec3 r = (n - l) * (n.dot(l) * 2.0);` with `vec3 r = ReflectDirection(l, n);`. Mind the argument order: light first, normal second.
  - Includes (lines 5-9): add `#include "../Lighting/Reflection.h"` as one line, with no extra blank line (criterion 7 counts lines).
  - `r` is used only at line 90 (`fs`), and `fs` only at line 93 (`specular`). Ambient (line 78) and diffuse (lines 89 and 92) do not depend on it.
- **`CMakeLists.txt`** (48 lines): append after line 48.
  - Add the executable `lighting_test`, built from `tests/lighting_test.cpp`, `src/lib/Lighting/Reflection.cpp` and `src/lib/Math/vec3.cpp`, and register it with `add_test(NAME lighting_test COMMAND lighting_test)`. `enable_testing()` is already at line 42.
  - The glob at line 32 picks up `Reflection.cpp` for `imagin3d` when CMake is configured again, which the build gate does.
  - This file is in `human_review_paths` (`ai-kit.toml:42`), so the merge waits for `kit approve`.

### Used as they are, not changed

- **`src/lib/Math/vec3.h` and `vec3.cpp`**: `operator-` (19-21), `operator*(double)` (23-25), `dot` (37-39), `cross` (41-47), `magnitude` (49-51), `normalize` (53-57), line numbers in `vec3.cpp`. There is no unary minus and no `double * vec3`, so write the vector first. `vec3(double)` is implicit, so keep scalar factors typed as `double`.
- **`src/lib/Scene/Scene.cpp:27`**: `Scene::Render` is the only caller of `CalculateObjectLighting`, which is private (`Scene.h:40`). Its signature stays.
- **`Object::Normal` implementations**: sphere, cylinder, cone and triangle (and so meshes) normalize the result. `Plane::Normal` (`src/lib/Plane/Plane.cpp:35-37`) returns the stored normal, and both planes in `src/main.cpp:20-21` are given unit normals. `l` is normalized at `Scene.cpp:85`.

## Out of scope

- Colour clamping (`Scene.cpp:28-30`), the 501 x 501 render loop (lines 23-24), shadows (`isLightObstructed`), materials and the camera.
- Gating the specular term on `n.l > 0`, or flipping normals towards the viewer.
- Any change to the ambient or diffuse terms, to `fs`, or to `v`, `n` and `l`.
- Normalizing or validating normals in `Plane` or any other object.
- Changes to `vec3`, to `Scene.h`, or to `tests/camera_test.cpp`.
- Image comparison tests, tests that link raylib, and any third-party test framework.
- Edits to `checklist.md`, `README.md`, `ai-kit.toml` or `route.toml`.
