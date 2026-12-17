#ifndef PERSPECTIVECAMERA_H
#define PERSPECTIVECAMERA_H

#include "../Math/vec3.h"
#include "../VectorRay/VectorRay.h"

struct CameraParams {
  vec3 Eye = vec3(0, 0, 0);
  vec3 At = vec3(0, 0, -1);
  vec3 Up = vec3(0, 1, 0);
  double FocalDistance = 30;
  double XMin = -25;
  double XMax = 25;
  double YMin = -25;
  double YMax = 25;
};

class PerspectiveCamera {
public:
  // Throws std::invalid_argument if Eye == At, Up is zero or Up is parallel to the view direction.
  explicit PerspectiveCamera(const CameraParams& params);

  vec3 PixelPosition(int row, int col, int rows, int cols) const;
  VectorRay PrimaryRay(int row, int col, int rows, int cols) const;

  vec3 I() const;
  vec3 J() const;
  vec3 K() const;

private:
  vec3 eye;
  double focalDistance;
  double xMin, xMax, yMin, yMax;
  vec3 i, j, k;
};

#endif //PERSPECTIVECAMERA_H
