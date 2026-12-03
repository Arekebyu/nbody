#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

constexpr double G = 6.6743e-11 * 1e13;
constexpr double eps = std::numeric_limits<double>::epsilon();
constexpr double theta = 0.5;

struct Node{
  // aggregate values
  double pos[3];
  double mass;
  // bounds on box
  double b_min[3];
  double b_max[3];
  // indexing
  size_t first_child;   // integer storing index of first child
  uint8_t child;          // ith bit corresponds to ith child existing
  size_t num_particles;
};
struct Tree{
private:

  std::vector<double> acc_x;
  std::vector<double> acc_y;
  std::vector<double> acc_z;

  std::vector<double> node_m;
  std::vector<double> node_x;
  std::vector<double> node_y;
  std::vector<double> node_z;

public:

  size_t n;
  std::vector<uint_fast64_t> keys;
  // below are properties of the particles
  std::vector<double> m;
  std::vector<double> x;
  std::vector<double> y;
  std::vector<double> z;
  std::vector<double> vx;
  std::vector<double> vy;
  std::vector<double> vz;
  // 
  Tree(
      std::vector<double> m,
      std::vector<double> x, std::vector<double> y, std::vector<double> z,
      std::vector<double> vx, std::vector<double> vy, std::vector<double> vz);
  void update(double dt);
  void aggregate();
private:
  void sort_agg();
};


