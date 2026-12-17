## Goal

Add a configurable perspective camera (checklist items 2.1 and 2.2) and make `Scene::Render` take its primary rays from it. Today the eye, the view direction (-Z), the focal distance (30) and a window centred on the axis are fixed. The camera takes Eye, At, Up, the focal distance `d` and the window `xmin, xmax, ymin, ymax`. Its defaults reproduce the current image. The change also creates the project's first test suite, run by `ctest`.

Readings chosen where the intent leaves room:

- **Basis.** `k = normalize(Eye - At)` (points backwards), `i = normalize(Up x k)`, `j = k x i`. The defaults give `i = (1,0,0)`, `j = (0,1,0)`, `k = (0,0,1)`.
- **Up is a direction vector**, as the intent says, not a point as the checklist's "Up point" suggests.
- **Window coordinates are in the camera's frame.** The point at window coordinates `(x, y)` is `Eye + x*i + y*j - d*k`. Pixel `(row, col)` of a `rows x cols` canvas has `x = xmin + dx/2 + col*dx` and `y = ymax - dy/2 - row*dy`, with `dx = (xmax - xmin)/cols` and `dy = (ymax - ymin)/rows`.
- **"Rays equal"** (criterion 1) means that the origin, the point on the window and the normalized direction all match, component by component.
- **"Is an error"** means that constructing the camera throws `std::invalid_argument`. Up counts as parallel when `|normalize(Up) x k| < 1e-9`, because rounding can leave a tiny non-zero cross product. Eye equal to At and a zero Up have no valid basis either, so they throw the same exception.

## Acceptance criteria

Criteria 1 to 7 are each proved by at least one test run by `ctest`. The tolerance is 1e-9 per component unless stated.

1. A default-constructed camera configuration has Eye `(0,0,0)`, At `(0,0,-1)`, Up `(0,1,0)`, `d = 30` and window `[-25, 25] x [-25, 25]`. For every `row` and `col` in 0..499 on a 500 x 500 canvas:
   - the window point equals `(-25 + 0.05 + col*0.1, 25 - 0.05 - row*0.1, -30)`;
   - the ray origin equals `(0,0,0)`;
   - the ray direction equals that of `VectorRay((0,0,0), <that point>)`.

   The test writes the expected formula out itself and does not call the camera to get it.
2. With a window symmetric around the axis, the window centre equals `Eye + d * normalize(At - Eye)`. Cases:
   - Eye `(1,2,3)`, At `(4,6,3)`, Up `(0,0,1)`, `d = 10` gives `(7,10,3)`;
   - at least two more Eye/At pairs, one with all three components of `At - Eye` non-zero.

   The only pixel of a 1 x 1 canvas is the window centre, so no extra accessor is needed.
3. With the default Eye, At, Up and `d`, window `[-10, 30] x [-5, 15]` and a canvas of 20 rows x 80 columns (`dx = 0.5`, `dy = 1`):
   - pixel (row 0, col 0) is at `(-9.75, 14.5, -30)`;
   - pixel (row 19, col 79) is at `(29.75, -4.5, -30)`.
4. An Up that is not perpendicular to the view direction is corrected:
   - Eye `(0,0,0)`, At `(0,0,-1)`, Up `(0,1,1)` gives `j = (0,1,0)`;
   - Eye `(1,2,3)`, At `(4,6,8)`, Up `(0,1,0)` gives `|j.k|`, `|i.j|` and `|i.k|` below 1e-9, `i`, `j`, `k` of length 1, and `j.Up > 0`.
5. Construction throws `std::invalid_argument` for each of these, with Eye `(0,0,0)`:
   - At `(0,0,-1)` with Up `(0,0,1)`, and with Up `(0,0,-5)`;
   - At `(1,2,3)` with Up `(0.1,0.2,0.3)`.
6. Construction throws `std::invalid_argument` when Eye equals At, and when Up is `(0,0,0)`.
7. An Up close to the view direction but not parallel (At `(0,0,-1)`, Up `(0,0.001,1)`) does not throw, and gives finite `i`, `j`, `k` with `j = (0,1,0)`.
8. The camera does not depend on raylib:
   - `g++ -std=c++23 -fsyntax-only src/lib/Camera/PerspectiveCamera.cpp` exits with 0;
   - `g++ -std=c++23 -MM src/lib/Camera/PerspectiveCamera.cpp` lists no path containing `raylib`;
   - the test target in `CMakeLists.txt` neither links raylib nor uses its include directories.
9. Both project gates exit with 0, and the first still builds the `imagin3d` executable:
   - `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j`
   - `ctest --test-dir build --output-on-failure --no-tests=error`
10. The renderer uses the camera: `grep -rnE "FIXED_Z|FIXED_ORIGIN|cameraPosition|windowWidth|windowHeight" src` finds nothing, and `src/lib/Scene/Scene.cpp` gets its primary ray from the camera.

## Code seams

### New files

- **`src/lib/Camera/PerspectiveCamera.h` and `.cpp`**
  - Do not name the class `Camera`: raylib 5.5 declares `typedef Camera3D Camera` in the global namespace (`raylib.h:334`), and `Scene.cpp` includes both headers.
  - `struct CameraParams` with `Eye`, `At`, `Up`, `FocalDistance`, `XMin`, `XMax`, `YMin`, `YMax`, and the defaults of criterion 1 as member initializers.
  - `class PerspectiveCamera`, with an explicit constructor from `CameraParams` that validates and computes the basis, and const methods:
    - `vec3 PixelPosition(int row, int col, int rows, int cols)`;
    - `VectorRay PrimaryRay(int row, int col, int rows, int cols)`, which returns `VectorRay(eye, PixelPosition(...))`;
    - `I()`, `J()` and `K()`.
  - Do not reject `row == rows` or `col == cols`: the renderer's 501 x 501 loop stays and asks for them.
  - Include only `../Math/vec3.h`, `../VectorRay/VectorRay.h` and standard headers.
- **`tests/camera_test.cpp`**: a plain executable that returns non-zero on failure, with no new dependency.
  - Keep it outside `src/`, because the glob at `CMakeLists.txt:32` would pull its `main` into `imagin3d`.
  - Do not use `assert()`: the gate builds in Release, where `NDEBUG` removes it and every test would pass.

### Files to change

- **`src/lib/Scene/Scene.cpp`**
  - Line 11: remove `FIXED_Z`.
  - Lines 13-23 (constructor): build the camera from the params, in place of `cameraPosition`, `windowWidth` and `windowHeight` (lines 14, 18, 19). `PerspectiveCamera` has no default constructor, so use the member initializer list.
  - Lines 28-29 and 33-39 (`Render`): replace `deltaY`, `deltaX`, `currentPosition` and the ray construction with `PrimaryRay(row, col, canvasRowsNumber, canvasColsNumber)`. Leave the loop bounds at lines 31-32 and the code from line 40 on unchanged.
- **`src/lib/Scene/Scene.h`**
  - Lines 14-24 (`SceneParams`): replace `CameraPosition` (15), `WindowWidth` (19) and `WindowHeight` (20) with one `CameraParams` field, placed first. Keep the order of the remaining fields, because `main.cpp` uses designated initializers.
  - Lines 32, 36, 37 (`Scene`): replace the three private members with one `PerspectiveCamera`.
- **`src/lib/Scene/Parameters.h`**
  - Lines 15, 16 and 20: remove `WINDOW_WIDTH`, `WINDOW_HEIGHT` and `FIXED_ORIGIN`, which are then unused. Only `Scene.h` uses them today.
  - Keep `CANVAS_WIDTH`, `CANVAS_HEIGHT`, `FPS`, `N_COL` and `N_ROW`.
- **`CMakeLists.txt`** (39 lines): append after line 39.
  - Call `enable_testing()` in this top-level file. The calls inside raylib's own subdirectories do not register tests for this project.
  - Add a test executable built from `tests/camera_test.cpp`, `src/lib/Camera/PerspectiveCamera.cpp`, `src/lib/VectorRay/VectorRay.cpp` and `src/lib/Math/vec3.cpp`, and register it with `add_test`.
  - The `src/*.cpp` glob at line 32 picks up the new camera source when CMake is configured again, which the build gate does.
  - This file is in `human_review_paths` (`ai-kit.toml:39`), so the merge waits for `kit approve`.

### Used as they are, not changed

- **`src/lib/Math/vec3.h` and `vec3.cpp`**: `cross` (41-47), `dot` (37-39), `magnitude` (49-51), `normalize` (53-57). `normalize` throws `std::runtime_error` on a zero vector, which is not the required type, so check for Eye equal to At and for a zero Up before calling it.
- **`src/lib/VectorRay/VectorRay.h` and `.cpp`**: `VectorRay(start, end)`, `Origin()` and the normalized `Direction()`. The end point is private, which is why the camera exposes `PixelPosition`.
- **`src/main.cpp:73-78`**: the only place that builds a `Scene`. It sets no camera field, so it compiles unchanged and gets the default camera.

## Out of scope

- Projections other than perspective.
- Keyboard, mouse or GUI camera controls.
- Any change to the lighting or shadows, or to the objects and the camera position in `main.cpp`.
- The known bugs in `Scene.cpp`: the specular reflection vector (line 100), the missing colour clamping (lines 42-44) and the 501 x 501 loop (lines 31-32).
- Validation of `d`, the window bounds or the canvas size (for example `d <= 0` or `xmin >= xmax`).
- Changes to `vec3` or `VectorRay`, a third-party test framework, and tests for code other than the camera.
- Edits to `checklist.md`, `README.md`, `ai-kit.toml` or `route.toml`.
