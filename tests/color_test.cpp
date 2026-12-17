#include <iostream>
#include <limits>

#include "../src/lib/Lighting/ColorByte.h"

static int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << __FILE__ << ":" << __LINE__ << ": FAILED: " #cond "\n"; \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

static void TestInRangeLiterals() {
    CHECK(ColorComponentToByte(0.0) == 0);
    CHECK(ColorComponentToByte(0.25) == 63);
    CHECK(ColorComponentToByte(0.5) == 127);
    CHECK(ColorComponentToByte(0.75) == 191);
    CHECK(ColorComponentToByte(0.999) == 254);
    CHECK(ColorComponentToByte(1.0) == 255);
}

static void TestAboveOneGives255() {
    CHECK(ColorComponentToByte(1.004) == 255);
    CHECK(ColorComponentToByte(1.5) == 255);
    CHECK(ColorComponentToByte(1.7) == 255);
    CHECK(ColorComponentToByte(2.0) == 255);
    CHECK(ColorComponentToByte(10.0) == 255);
    CHECK(ColorComponentToByte(1e300) == 255);
    CHECK(ColorComponentToByte(std::numeric_limits<double>::infinity()) == 255);
}

static void TestSameAsOldExpression() {
    for (int i = 0; i <= 10000; ++i) {
        double c = i / 10000.0;
        CHECK(ColorComponentToByte(c) == static_cast<unsigned char>(c * 255));
    }
    for (int k = 0; k <= 255; ++k) {
        double c = k / 255.0;
        CHECK(ColorComponentToByte(c) == static_cast<unsigned char>(c * 255));
    }
}

int main() {
    TestInRangeLiterals();
    TestAboveOneGives255();
    TestSameAsOldExpression();
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "color_test: all checks passed\n";
    return 0;
}
