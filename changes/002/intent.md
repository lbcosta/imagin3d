# Change 002

Fix the specular reflection vector in the scene lighting

`Scene::CalculateObjectLighting` (src/lib/Scene/Scene.cpp) computes the reflection of the light direction l about the surface normal n as `(n - l) * (2 * n.l)`. The correct vector is `2 * (n.l) * n - l`. Specular highlights are therefore wrong in shape and place.

Fix the vector, and prove the fix with numeric tests run by `ctest`, without raylib and without opening a window. The rendered image is expected to change only in the specular term.

Out of scope: colour clamping, the 501 x 501 render loop, shadows, materials and the camera.
