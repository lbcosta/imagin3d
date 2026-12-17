## Goal

Stop over-bright pixels from getting a wrong colour. `Scene::Render` converts each colour component with `static_cast<unsigned char>(color * 255)`. When the lighting adds up to more than 1, the product can exceed 255 and no longer fits in a byte. Each component is now limited to 1 before the conversion, so an over-bright component becomes 255. The conversion moves to a small function with no raylib dependency, so that `ctest` can check it numerically without opening a window.

Readings chosen where the intent leaves room:

- **Each component is limited on its own.** The other components are not scaled to keep the hue, since that would be tone mapping.
- **Only the upper limit is added.** The intent says "limit each component to 1", so negative and NaN inputs get no special handling and no test. Negative values do not occur today: the lights in `src/main.cpp` are positive, and `fd` and `fs` in `CalculateObjectLighting` are never below 0.
- **What the numeric tests cover.** `Scene.cpp` needs raylib, so the tests call the extracted function. Criteria 5 and 6 check by command that `Scene::Render` uses it and that nothing else there changes.

## Acceptance criteria

Criteria 1 to 3 are each proved by at least one test run by `ctest`, comparing bytes for exact equality. `ColorComponentToByte(c)` is the new function (see Code seams).

1. Components from 0 to 1 give these bytes, written as literals in the test. The fraction is still cut off, not rounded:

   | `c` | Expected |
   |---|---|
   | `0.0` | 0 |
   | `0.25` | 63 |
   | `0.5` | 127 |
   | `0.75` | 191 |
   | `0.999` | 254 |
   | `1.0` | 255 |

2. Components above 1 give 255: `1.004`, `1.5`, `1.7`, `2.0`, `10.0`, `1e300` and `std::numeric_limits<double>::infinity()`.
3. For every `c = i / 10000.0` with `i` from 0 to 10000, and every `c = k / 255.0` with `k` from 0 to 255, `ColorComponentToByte(c)` equals today's expression, `static_cast<unsigned char>(c * 255)`, written out in the test.
4. The function and its test do not depend on raylib:
   - `g++ -std=c++23 -fsyntax-only src/lib/Lighting/ColorByte.cpp` exits with 0;
   - `g++ -std=c++23 -MM src/lib/Lighting/ColorByte.cpp tests/color_test.cpp` lists no path containing `raylib`;
   - `grep -E "target_(link_libraries|include_directories)\(color_test" CMakeLists.txt` finds nothing.
5. The scene uses the function for all three channels:
   - `grep -cF "pixel.r = ColorComponentToByte(color.r);" src/lib/Scene/Scene.cpp` prints `1`, and so do the same commands for `g` and `b`;
   - `grep -F "static_cast<unsigned char>" src/lib/Scene/Scene.cpp` finds nothing.
6. Nothing else in the existing code changes:
   - `git diff main --numstat -- src/lib/Scene/Scene.cpp` reports 4 lines added (the `#include` and the three conversions) and 3 removed (the old conversions);
   - `git diff main --diff-filter=MDR --name-only -- src tests CMakeLists.txt` lists exactly `CMakeLists.txt` and `src/lib/Scene/Scene.cpp`.
7. Both commands exit with 0, and the first still builds the `imagin3d` executable:
   - `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j`
   - `ctest --test-dir build --output-on-failure --no-tests=error`, which runs `camera_test`, `lighting_test` and `color_test`.

## Code seams

### New files

- **`src/lib/Lighting/ColorByte.h` and `ColorByte.cpp`**, in the style of `Reflection.h` and `Reflection.cpp` in the same folder (include guard, short contract comment)
  - One free function: `unsigned char ColorComponentToByte(double component);`, returning `static_cast<unsigned char>(std::min(component, 1.0) * 255)`.
  - Limit the component before multiplying and casting. Limiting after the cast is too late.
  - The `.cpp` needs only `ColorByte.h` and `<algorithm>`. It does not need `vec3`.
- **`tests/color_test.cpp`**: a plain executable that returns non-zero on failure, in the style of `tests/lighting_test.cpp` (the `CHECK` macro, lines 8-16; `main`, lines 75-85).
  - Copy the `CHECK` macro instead of extracting a shared header, so that the existing tests stay unchanged.
  - Do not use `assert()`: the gate builds in Release, where `NDEBUG` removes it.
  - Keep it outside `src/`, because the glob at `CMakeLists.txt:32` would pull its `main` into `imagin3d`.

### Files to change

- **`src/lib/Scene/Scene.cpp`**
  - Lines 29-31, in `Scene::Render` (lines 21-40): replace the three casts with `pixel.r = ColorComponentToByte(color.r);` and the same for `g` and `b`. Line 32 (`pixel.a = 255`) and line 34 (`GRAY` background) stay.
  - Includes (lines 5-10): add `#include "../Lighting/ColorByte.h"` next to line 6, with no extra blank line (criterion 6 counts lines).
- **`CMakeLists.txt`** (54 lines): append after line 54. The file appears to have no final newline, so start the new block on its own line.
  - Add the executable `color_test`, built from `tests/color_test.cpp` and `src/lib/Lighting/ColorByte.cpp`, and register it with `add_test(NAME color_test COMMAND color_test)`. `enable_testing()` is already at line 42.
  - The glob at line 32 picks up `ColorByte.cpp` for `imagin3d` when CMake is configured again, which the build gate does.
  - This file is in `human_review_paths` (`ai-kit.toml:42`), so the merge waits for `kit approve`.

### Used as they are, not changed

- **`src/main.cpp:82`**: the only caller of `Scene::Render`. Its signature (`Scene.h:29`) stays.
- **`Scene::CalculateObjectLighting`** (`Scene.cpp:68-99`): returns the unlimited sum `ambient + diffuse + specular` as a `vec3`, and keeps doing so. `Scene::Render` is its only caller.
- **`src/lib/Math/vec3.h:10-13`**: `r`, `g` and `b` are `double`, so they match the parameter of the new function.

## Out of scope

- Tone mapping, gamma, and scaling a colour to keep its hue.
- Rounding changes: the conversion still cuts off the fraction and still multiplies by 255.
- The lighting formulas, materials and light intensities, including any limit inside `CalculateObjectLighting`.
- The 501 x 501 render loop (`Scene.cpp:24-25`) and the camera.
- A lower limit at 0, or handling of NaN.
- Changes to `vec3`, `Scene.h`, `Reflection.h`, `Reflection.cpp`, `tests/camera_test.cpp` or `tests/lighting_test.cpp`.
- Image comparison tests, tests that link raylib, and any third-party test framework.
- Edits to `checklist.md`, `README.md`, `ai-kit.toml` or `route.toml`.
