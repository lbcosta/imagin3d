#include "PerspectiveCamera.h"

#include <stdexcept>

PerspectiveCamera::PerspectiveCamera(const CameraParams& params)
    : eye(params.Eye),
      focalDistance(params.FocalDistance),
      xMin(params.XMin),
      xMax(params.XMax),
      yMin(params.YMin),
      yMax(params.YMax) {
    const vec3 back = params.Eye - params.At;
    if (back.magnitude() == 0.0) {
        throw std::invalid_argument("PerspectiveCamera: Eye equals At");
    }
    if (params.Up.magnitude() == 0.0) {
        throw std::invalid_argument("PerspectiveCamera: Up is the zero vector");
    }

    k = back.normalize();
    const vec3 upDir = params.Up.normalize();
    if (upDir.cross(k).magnitude() < 1e-9) {
        throw std::invalid_argument("PerspectiveCamera: Up is parallel to the view direction");
    }

    i = params.Up.cross(k).normalize();
    j = k.cross(i);
}

vec3 PerspectiveCamera::PixelPosition(int row, int col, int rows, int cols) const {
    const double dx = (xMax - xMin) / cols;
    const double dy = (yMax - yMin) / rows;
    const double x = xMin + dx / 2 + col * dx;
    const double y = yMax - dy / 2 - row * dy;
    return eye + i * x + j * y - k * focalDistance;
}

VectorRay PerspectiveCamera::PrimaryRay(int row, int col, int rows, int cols) const {
    return VectorRay(eye, PixelPosition(row, col, rows, cols));
}

vec3 PerspectiveCamera::I() const { return i; }
vec3 PerspectiveCamera::J() const { return j; }
vec3 PerspectiveCamera::K() const { return k; }
