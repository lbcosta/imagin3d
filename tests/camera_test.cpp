#include <cmath>
#include <iostream>
#include <stdexcept>

#include "../src/lib/Camera/PerspectiveCamera.h"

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

static bool throwsInvalid(const vec3& eye, const vec3& at, const vec3& up) {
    CameraParams p;
    p.Eye = eye;
    p.At = at;
    p.Up = up;
    try {
        PerspectiveCamera c(p);
    } catch (const std::invalid_argument&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

static void testDefaultRays() {
    PerspectiveCamera cam{CameraParams{}};
    for (int row = 0; row < 500; row++) {
        for (int col = 0; col < 500; col++) {
            const vec3 expected(-25 + 0.05 + col * 0.1, 25 - 0.05 - row * 0.1, -30);
            const vec3 got = cam.PixelPosition(row, col, 500, 500);
            const VectorRay ray = cam.PrimaryRay(row, col, 500, 500);
            const VectorRay ref(vec3(0, 0, 0), expected);
            if (!near(got, expected) || !near(ray.Origin(), vec3(0, 0, 0)) ||
                !near(ray.Direction(), ref.Direction())) {
                std::cerr << "default ray mismatch at " << row << "," << col << "\n";
                ++failures;
                return;
            }
        }
    }
}

static void testWindowCentre() {
    struct Case { vec3 eye, at, up; double d; vec3 expected; };
    const double s = std::sqrt(3.0);
    Case cases[] = {
        {vec3(1, 2, 3), vec3(4, 6, 3), vec3(0, 0, 1), 10, vec3(7, 10, 3)},
        {vec3(0, 0, 0), vec3(0, 5, 0), vec3(0, 0, 1), 4, vec3(0, 4, 0)},
        {vec3(1, 1, 1), vec3(2, 2, 2), vec3(0, 1, 0), 6, vec3(1 + 6 / s, 1 + 6 / s, 1 + 6 / s)},
    };
    for (const Case& c : cases) {
        CameraParams p;
        p.Eye = c.eye;
        p.At = c.at;
        p.Up = c.up;
        p.FocalDistance = c.d;
        PerspectiveCamera cam(p);
        CHECK(near(cam.PixelPosition(0, 0, 1, 1), c.expected));
    }
}

static void testAsymmetricWindow() {
    CameraParams p;
    p.XMin = -10;
    p.XMax = 30;
    p.YMin = -5;
    p.YMax = 15;
    PerspectiveCamera cam(p);
    CHECK(near(cam.PixelPosition(0, 0, 20, 80), vec3(-9.75, 14.5, -30)));
    CHECK(near(cam.PixelPosition(19, 79, 20, 80), vec3(29.75, -4.5, -30)));
}

static void testUpCorrection() {
    {
        CameraParams p;
        p.Up = vec3(0, 1, 1);
        PerspectiveCamera cam(p);
        CHECK(near(cam.J(), vec3(0, 1, 0)));
    }
    {
        CameraParams p;
        p.Eye = vec3(1, 2, 3);
        p.At = vec3(4, 6, 8);
        p.Up = vec3(0, 1, 0);
        PerspectiveCamera cam(p);
        CHECK(near(cam.J().dot(cam.K()), 0));
        CHECK(near(cam.I().dot(cam.J()), 0));
        CHECK(near(cam.I().dot(cam.K()), 0));
        CHECK(near(cam.I().magnitude(), 1));
        CHECK(near(cam.J().magnitude(), 1));
        CHECK(near(cam.K().magnitude(), 1));
        CHECK(cam.J().dot(p.Up) > 0);
    }
}

static void testErrors() {
    const vec3 o(0, 0, 0);
    CHECK(throwsInvalid(o, vec3(0, 0, -1), vec3(0, 0, 1)));
    CHECK(throwsInvalid(o, vec3(0, 0, -1), vec3(0, 0, -5)));
    CHECK(throwsInvalid(o, vec3(1, 2, 3), vec3(0.1, 0.2, 0.3)));
    CHECK(throwsInvalid(vec3(1, 2, 3), vec3(1, 2, 3), vec3(0, 1, 0)));
    CHECK(throwsInvalid(o, vec3(0, 0, -1), vec3(0, 0, 0)));
}

static void testNearParallelUp() {
    CameraParams p;
    p.Up = vec3(0, 0.001, 1);
    try {
        PerspectiveCamera cam(p);
        const vec3 v[] = {cam.I(), cam.J(), cam.K()};
        for (const vec3& a : v) CHECK(std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z));
        CHECK(near(cam.J(), vec3(0, 1, 0)));
    } catch (...) {
        CHECK(false);
    }
}

int main() {
    testDefaultRays();
    testWindowCentre();
    testAsymmetricWindow();
    testUpCorrection();
    testErrors();
    testNearParallelUp();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "all camera tests passed\n";
    return 0;
}
