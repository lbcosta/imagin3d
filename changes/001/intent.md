# Change 001

Add a configurable camera (checklist items 2.1 and 2.2)

The scene is rendered from a fixed eye, looking down -Z, with a fixed window. Add a camera that takes:
- eye position (Eye), look-at point (At) and up vector (Up);
- focal distance (d) and the window coordinates (xmin, xmax, ymin, ymax).

The renderer gets its primary rays from this camera. The default camera reproduces the current image.

Acceptance criteria, all proved by tests run by `ctest`:
1. With Eye (0,0,0), At (0,0,-1), Up (0,1,0), the current focal distance d = 30 and the window [-25, 25] x [-25, 25], the rays of the 500 x 500 pixels equal the ones the current code builds, within 1e-9.
2. The window centre is at Eye + d * normalize(At - Eye), for any Eye and At (for a window symmetric around the view axis).
3. An asymmetric window (xmin..xmax, ymin..ymax) moves the first pixel to xmin + dx/2, where dx is the pixel width. The same holds for the vertical axis: the first row is at ymax - dy/2.
4. An Up that is not perpendicular to the view direction is corrected: the camera's j axis comes out orthogonal to k.
5. An Up parallel to the view direction is an error, never NaN.
6. The camera compiles without raylib. This change also creates the project's test suite, run by `ctest`.

Out of scope: projections other than perspective, keyboard or GUI controls, changes to the lighting, and the known bugs in Scene.cpp (specular reflection vector, colour clamping, the 501 x 501 loop).
