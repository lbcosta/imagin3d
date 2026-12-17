#ifndef IMAGIN3D_REFLECTION_H
#define IMAGIN3D_REFLECTION_H

#include "../Math/vec3.h"

// Reflection of the light direction l about the normal n: 2 * (n.l) * n - l.
// l points from the surface to the light; both vectors must be unit length.
// Nothing is normalized or validated here.
vec3 ReflectDirection(const vec3& l, const vec3& n);

#endif
