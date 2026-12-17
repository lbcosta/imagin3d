## Goal

Make `Scene::Render` trace each canvas pixel exactly once and nothing outside the canvas. Its two loops use `<=`, so on the 500 x 500 canvas they trace 501 x 501 = 251,001 rays instead of 250,000. Changing both comparisons to `<` fixes it. The visible image does not change: the extra row and column are drawn at `row = 500` and `col = 500`, outside the 500 x 500 window.

Readings chosen where the intent leaves room:

- **The production change is two characters, and no code is extracted.** `Scene.cpp` uses only three names from raylib: `Color`, `GRAY` and `DrawPixel`. A test can therefore compile the real `Scene.cpp` against a small stand-in `raylib.h` and record the calls. The cost is one test, one small test-only header and a `CMakeLists.txt` block. This was preferred to checking the loops only by `grep`, because the intent asks to prove by `ctest` whatever can be proved that way.
- **"The visible image must not change" is proved in two parts.**
  - By `ctest` (criteria 1 to 3): every canvas pixel is still drawn, at the same position, with the ray the camera gives for it, and background pixels keep their colour.
  - Only by a command on the source (criteria 4 and 5): the colour of pixels that hit an object is unchanged, because no other line of `Scene.cpp` changes, and the window is still the size of the canvas.
- **Not checked:** the image drawn by the real raylib. No criterion opens a window or compares images.

## Acceptance criteria

Criteria 1 to 3 are each proved by at least one test in `scene_test`, run by `ctest`. The test calls the real `Scene::Render` once per scene, with a recording `DrawPixel` and one fake object that counts calls to `RayIntersection` and always misses (returns `-1`). A miss costs exactly one call per traced ray.

1. With the default canvas size of `SceneParams`, one `Render()` gives:
   - exactly 250,000 calls to `RayIntersection`;
   - exactly 250,000 calls to `DrawPixel`;
   - exactly one `DrawPixel` call for each `(col, row)` with `0 <= col < 500` and `0 <= row < 500`, and none outside that range.
2. With `CanvasRowsNumber = 3` and `CanvasColsNumber = 5`, one `Render()` gives exactly 15 calls to each function, with one `DrawPixel` call for each `(col, row)` with `0 <= col < 5` and `0 <= row < 3`, and none outside. This catches swapped rows and columns.
3. In both scenes, for every `DrawPixel(col, row, color)` call:
   - the last ray given to the fake object has the same origin and direction as `PerspectiveCamera(CameraParams{}).PrimaryRay(row, col, rows, cols)`, within `1e-9` per component;
   - `color` is `{130, 130, 130, 255}`, the background `GRAY`.
4. Only the two loop conditions change in `Scene.cpp` (checked on the source):
   - `git diff main --numstat -- src/lib/Scene/Scene.cpp` reports 2 lines added and 2 removed;
   - `grep -cF "for (int row = 0; row < this->canvasRowsNumber; row++) {" src/lib/Scene/Scene.cpp` prints `1`;
   - `grep -cF "for (int col = 0; col < this->canvasColsNumber; col++) {" src/lib/Scene/Scene.cpp` prints `1`.
5. No other existing source, test or build file changes (checked on the source): `git diff main --diff-filter=MDR --name-only -- src tests CMakeLists.txt` lists exactly `CMakeLists.txt` and `src/lib/Scene/Scene.cpp`. The window size in `Parameters.h` and `main.cpp` therefore stays as it is.
6. The new test does not depend on raylib:
   - `g++ -std=c++23 -MM -I tests/stubs src/lib/Scene/Scene.cpp tests/scene_test.cpp | grep -oE "[^ ]*raylib[^ ]*" | sort -u` prints only `tests/stubs/raylib.h`;
   - `grep -E "target_link_libraries\(scene_test" CMakeLists.txt` finds nothing.
7. Both commands exit with 0, and the first still builds the `imagin3d` executable:
   - `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j`
   - `ctest --test-dir build --output-on-failure --no-tests=error`, which runs `camera_test`, `lighting_test`, `color_test` and `scene_test`.

## Code seams

### Files to change

- **`src/lib/Scene/Scene.cpp`**, in `Scene::Render` (lines 22-41)
  - Line 25: `row <= this->canvasRowsNumber` becomes `row < this->canvasRowsNumber`.
  - Line 26: `col <= this->canvasColsNumber` becomes `col < this->canvasColsNumber`.
  - Nothing else in the file changes.
- **`CMakeLists.txt`** (59 lines): append a block after line 59. The file may have no final newline, so make sure the block starts on its own line.
  - Add the executable `scene_test`, built from:
    - `tests/scene_test.cpp`
    - `src/lib/Scene/Scene.cpp`
    - `src/lib/Camera/PerspectiveCamera.cpp`
    - `src/lib/VectorRay/VectorRay.cpp`
    - `src/lib/Lighting/Reflection.cpp`
    - `src/lib/Lighting/ColorByte.cpp`
    - `src/lib/Math/vec3.cpp`, `src/lib/Math/vec4.cpp` and `src/lib/Math/mat4.cpp` (every `Object` holds a `Transformer`, which builds a `mat4`)
  - Add `target_include_directories(scene_test PRIVATE tests/stubs)`. Set it on this target only, so that `imagin3d` keeps the real header.
  - Register it with `add_test(NAME scene_test COMMAND scene_test)`. `enable_testing()` is already at line 42.
  - `Transformable.cpp` should not be needed: its functions are not virtual and the test does not call them.
  - This file is in `human_review_paths` (`ai-kit.toml:42`), so the merge waits for `kit approve`.

### New files

- **`tests/stubs/raylib.h`**: the stand-in header, with an include guard and a comment saying it is for tests only. It holds only:
  - `struct Color` with `unsigned char r, g, b, a`;
  - `GRAY` as `Color{130, 130, 130, 255}`, the value in raylib 5.5;
  - the declaration `void DrawPixel(int posX, int posY, Color color);`.
- **`tests/scene_test.cpp`**: a plain executable that returns non-zero on failure, in the style of `tests/camera_test.cpp` (failure counter and `CHECK` macro, lines 7-15; `near` helpers, lines 17-20; `main`, lines 130-143).
  - It defines `DrawPixel`, which records the call. Check the range before using `col` and `row` as an index: the old loops would otherwise write out of bounds instead of failing cleanly.
  - The fake object derives from `Object` (`src/lib/Object/Object.h:15-28`) and overrides the pure virtual functions `RayIntersection`, `Normal` and `Transform` (the last from `Transformable.h:28`).
  - Report a mismatch once per scene rather than once per pixel, as `testDefaultRays` does (`tests/camera_test.cpp:45-50`).
  - Do not use `assert()`: the gate builds in Release, where `NDEBUG` removes it.
  - Keep both new files outside `src/`, because the glob at `CMakeLists.txt:32` would pull the test's `main` into `imagin3d`.

### Used as they are, not changed

- **`src/main.cpp:82`**: the only caller of `Scene::Render`. The window is opened at line 15 with `CANVAS_WIDTH` x `CANVAS_HEIGHT`.
- **`src/lib/Scene/Parameters.h:10-16`**: the window size and the canvas size (`N_ROW`, `N_COL`) are all 500.
- **`src/lib/Scene/Scene.h:15-23`**: `SceneParams`, whose defaults give the 500 x 500 canvas and the default camera. The test sets `CanvasRowsNumber`, `CanvasColsNumber` and `Objects` through it.
- **`Scene::GetClosestObject`** (`Scene.cpp:43-55`): calls `RayIntersection` once per object, so one object that always misses gives one call per ray.
- **`PerspectiveCamera::PrimaryRay`** (`src/lib/Camera/PerspectiveCamera.cpp:38-40`): already expects rows and columns counted from 0. `tests/camera_test.cpp` covers it.

## Out of scope

- Performance work beyond no longer tracing the extra row and column.
- The camera, the lighting, the colour conversion and the window size.
- Extracting the loop or an iteration helper from `Scene::Render`, or adding a drawing interface to `Scene`.
- The possible null pointer in `Scene::isLightObstructed` (`Scene.cpp:59-60`), when the light ray hits no object.
- Changes to the existing tests, or a shared header for the `CHECK` macro.
- Image comparison tests, tests that link raylib, and any third-party test framework.
- Edits to `checklist.md`, `README.md`, `ai-kit.toml` or `route.toml`.
