#include "structs.hpp"
#include <limits>


// Vec3d::Vec3d(double x, double y, double z){
//   this->x = x;
//   this->y = y;
//   this->z = z;
// }

double Vec3d::Norm2() {
  return this->x * this->x 
      + this->y * this->y 
      + this->z * this->z;
}

// Vec3d Vec3d::operator -(const Vec3d& other) const{
//   return Vec3d(
//       this->x - other.x,
//       this->y - other.y,
//       this->z - other.z
//       );
// }
//
// Vec3d Vec3d::operator *(double scale) const{
//   return Vec3d(
//       this->x * scale,
//       this->y * scale,
//       this->z * scale
//       );
// }

// body ops
Vec3d Body::Force(const Body& b1, const Body& b2) {
  // only includes direction, needs multiplication by mass
  // direction is from b1 to b2, so for b1, it's negative, and b2 positive.
  Vec3d direction = b1.pos - b2.pos;
  double scale = G / (direction.Norm2() + std::numeric_limits<double>::epsilon());
  return direction * scale;
}

Body Body::Merge(const Body& b1, const Body& b2){
  double mass = b1.mass + b2.mass;
  return Body{
    mass,
    b1.pos * (b1.mass / mass) + b2.pos * (b2.mass / mass),
    b1.vel * (b1.mass / mass) + b2.pos * (b2.mass / mass)
  };
}



