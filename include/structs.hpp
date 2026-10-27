#pragma once

#include <cmath>
#include <cstddef>
#include <vector>


const double G = 6.6743e-11;


struct Vec3d {
  double x;
  double y;
  double z;

  double Norm2();

  Vec3d operator +(const Vec3d& other) const {
    return Vec3d{
      x + other.x,
      y + other.y,
      z + other.z
    };
  }
  Vec3d operator -(const Vec3d& other) const {
    return Vec3d{
      x - other.x,
      y - other.y,
      z - other.z
    };
  }
  Vec3d operator *(const double& other) const {
    return Vec3d{
      x * other,
      y * other,
      z * other
    };
  }
  Vec3d operator /(const double& other) const {
    return Vec3d{
      x / other,
      y / other,
      z / other
    };
  }

};


struct Body {
  double mass;
  Vec3d pos;
  Vec3d vel;
  Vec3d acc;

  static Vec3d Force(const Body& b1, const Body& b2);
  Body Merge(const Body& b1, const Body& b2);


};

struct Node {
  Body center;    // functional center of mass
  std::size_t children[8];
};

struct Octtree{
  std::vector<Node> nodes;
  Node head;

  Octtree(std::vector<Node>);

  // Merges bodies
  Body Aggregate(std::size_t);

};



