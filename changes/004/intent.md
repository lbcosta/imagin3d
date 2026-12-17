# Change 004

Render exactly 500 x 500 pixels instead of 501 x 501

`Scene::Render` (src/lib/Scene/Scene.cpp) loops with `row <= canvasRowsNumber` and `col <= canvasColsNumber`, so it traces one row and one column that fall outside the canvas. For the 500 x 500 canvas that is 251,001 rays instead of 250,000.

Trace each canvas pixel exactly once and nothing outside the canvas. The visible image must not change. Prove by `ctest`, without raylib and without opening a window, whatever can be proved that way, and say which part is only checked by a command on the source. Prefer the smallest change: do not extract code only to make it testable if that costs more than the fix.

Out of scope: performance work, the camera, the lighting, the colour conversion and the window size.
