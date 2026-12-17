# Change 003

Clamp colours to 1 before converting them to bytes

`Scene::Render` (src/lib/Scene/Scene.cpp) converts each colour component with `static_cast<unsigned char>(color * 255)`. When the lighting adds up to more than 1, the value does not fit in a byte and the pixel gets a wrong colour.

Limit each component to 1 before the conversion, and prove it with numeric tests run by `ctest`, without raylib and without opening a window. A component that is already between 0 and 1 must give exactly the same byte as today.

Out of scope: tone mapping, gamma, rounding changes, the lighting formulas, the 501 x 501 render loop and the camera.
