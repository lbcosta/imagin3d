#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>

#include "../src/lib/Lighting/Reflection.h"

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

// Deterministic generator (LCG) returning values in [-1, 1).
static uint64_t state = 12345;
static double next() {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return static_cast<double>(state >> 11) / 4503599627370496.0 - 1.0;
}

static vec3 randomUnit() {
    for (;;) {
        vec3 v(next(), next(), next());
        double m = v.magnitude();
        if (m > 0.1 && m <= 1.0) return v * (1.0 / m);
    }
}

static void testKnownCases() {
    CHECK(near(ReflectDirection(vec3(0, 1, 0), vec3(0, 1, 0)), vec3(0, 1, 0)));
    CHECK(near(ReflectDirection(vec3(0.6, 0.8, 0), vec3(0, 1, 0)), vec3(-0.6, 0.8, 0)));
    CHECK(near(ReflectDirection(vec3(0, 0, 1), vec3(2.0 / 3, 2.0 / 3, 1.0 / 3)),
               vec3(4.0 / 9, 4.0 / 9, -7.0 / 9)));
    CHECK(near(ReflectDirection(vec3(1, 0, 0), vec3(0, 1, 0)), vec3(-1, 0, 0)));
    CHECK(near(ReflectDirection(vec3(0.6, -0.8, 0), vec3(0, 1, 0)), vec3(-0.6, -0.8, 0)));
}

static void testProperties() {
    int negatives = 0;
    for (int i = 0; i < 300; ++i) {
        vec3 l = randomUnit();
        vec3 n = randomUnit();
        if (n.dot(l) < 0) ++negatives;
        vec3 r = ReflectDirection(l, n);

        CHECK(near(r.magnitude(), 1.0));
        CHECK(near(n.dot(r), n.dot(l)));
        CHECK(near((l + r).cross(n), vec3(0, 0, 0)));

        // independent of the direction of the normal
        CHECK(near(r, ReflectDirection(l, n * -1.0)));
    }
    CHECK(negatives > 0);
}

static double specular(const vec3& v, const vec3& r, double s) { return std::pow(std::max(v.dot(r), 0.0), s); }

static void testSpecularFactor() {
    vec3 r = ReflectDirection(vec3(0.6, 0.8, 0), vec3(0, 1, 0));
    CHECK(near(specular(vec3(-0.6, 0.8, 0), r, 10), 1.0));
    CHECK(near(specular(vec3(0, 1, 0), r, 1), 0.8));
    CHECK(near(specular(vec3(0, 1, 0), r, 2), 0.64));
    CHECK(near(specular(vec3(0.8, -0.6, 0), r, 1), 0.0));
}

int main() {
    testKnownCases();
    testProperties();
    testSpecularFactor();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "all lighting checks passed\n";
    return 0;
}
