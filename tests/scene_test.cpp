#include <cmath>
#include <iostream>
#include <vector>

#include "raylib.h"
#include "../src/lib/Scene/Scene.h"

static int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": FAILED: " #cond "\n"; \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static bool near(double a, double b, double tol = 1e-9) { return std::fabs(a - b) <= tol; }
static bool near(const vec3& a, const vec3& b, double tol = 1e-9) {
    return near(a.x, b.x, tol) && near(a.y, b.y, tol) && near(a.z, b.z, tol);
}

// ---- recording state ----
static int expRows = 0, expCols = 0;
static long drawCalls = 0;
static long outOfRange = 0;
static std::vector<int> drawCount;  // expRows * expCols
static long intersectionCalls = 0;
static VectorRay lastRay(vec3(0, 0, 0), vec3(0, 0, -1));
static bool rayMismatch = false, colorMismatch = false;
static int mismatchRows = 0, mismatchCols = 0;
static PerspectiveCamera* refCamera = nullptr;

void DrawPixel(int posX, int posY, Color color) {
    ++drawCalls;
    if (posX < 0 || posX >= expCols || posY < 0 || posY >= expRows) {
        ++outOfRange;
        return;
    }
    ++drawCount[posY * expCols + posX];

    const VectorRay expected = refCamera->PrimaryRay(posY, posX, expRows, expCols);
    if (!near(lastRay.Origin(), expected.Origin()) || !near(lastRay.Direction(), expected.Direction())) {
        rayMismatch = true;
    }
    if (color.r != 130 || color.g != 130 || color.b != 130 || color.a != 255) {
        colorMismatch = true;
    }
}

class MissObject : public Object {
public:
    double RayIntersection(VectorRay ray) override {
        ++intersectionCalls;
        lastRay = ray;
        return -1;
    }
    vec3 Normal(VectorRay) override { return vec3(0, 0, 1); }
    void Transform() override {}
};

static void runScene(int rows, int cols, bool useDefaultSize) {
    SceneParams params;
    if (useDefaultSize) {
        rows = params.CanvasRowsNumber;
        cols = params.CanvasColsNumber;
    } else {
        params.CanvasRowsNumber = rows;
        params.CanvasColsNumber = cols;
    }
    MissObject obj;
    params.Objects.push_back(&obj);

    expRows = rows;
    expCols = cols;
    drawCalls = outOfRange = intersectionCalls = 0;
    rayMismatch = colorMismatch = false;
    drawCount.assign(static_cast<size_t>(rows) * cols, 0);
    PerspectiveCamera cam{CameraParams{}};
    refCamera = &cam;

    Scene scene(params);
    scene.Render();

    const long total = static_cast<long>(rows) * cols;
    CHECK(intersectionCalls == total);
    CHECK(drawCalls == total);
    CHECK(outOfRange == 0);

    long wrong = 0;
    for (int n : drawCount) if (n != 1) ++wrong;
    if (wrong != 0) {
        std::cerr << rows << "x" << cols << ": " << wrong << " canvas pixel(s) not drawn exactly once\n";
        ++failures;
    }
    if (rayMismatch) {
        std::cerr << rows << "x" << cols << ": ray differs from the camera's primary ray\n";
        ++failures;
    }
    if (colorMismatch) {
        std::cerr << rows << "x" << cols << ": background pixel is not GRAY\n";
        ++failures;
    }
    refCamera = nullptr;
}

int main() {
    runScene(0, 0, true);
    runScene(3, 5, false);
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "all scene tests passed\n";
    return 0;
}
