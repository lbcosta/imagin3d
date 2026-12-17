#include "ColorByte.h"

#include <algorithm>

unsigned char ColorComponentToByte(double component) {
    return static_cast<unsigned char>(std::min(component, 1.0) * 255);
}
