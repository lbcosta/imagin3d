#include "Reflection.h"

vec3 ReflectDirection(const vec3& l, const vec3& n) {
    return n * (2.0 * n.dot(l)) - l;
}
