#pragma once

#include <cmath>
#include <cstddef>
#include <vector>


const double G = 6.6743e-11 * 1e13;

struct state{
  size_t particles;
  std::vector<double> m;
  std::vector<double> x;
  std::vector<double> y;
  std::vector<double> z;
  std::vector<double> vx;
  std::vector<double> vy;
  std::vector<double> vz;
  void update_all(double dt);
};
