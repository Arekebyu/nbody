#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <random>
#include <vector>
#include "octree.hpp"

int main() {
  const size_t NUM_BODIES = 1e4;
  const double RADIUS = 100.0;
  const int NUM_FRAMES = 60;

  std::mt19937 engine(42);
  std::uniform_real_distribution<double> dist(0.0, RADIUS);

  auto make_vec = [&](double scale = 1.0) {
    std::vector<double> v(NUM_BODIES);
    std::generate(v.begin(), v.end(), [&] { return dist(engine) * scale; });
    return v;
  };

  Tree simulation(
      make_vec(30.0),
      make_vec(20.0), make_vec(20.0), make_vec(20.0),
      make_vec(), make_vec(), make_vec()
      );


  for(size_t i = 0 ; i < NUM_FRAMES; ++i) {
    simulation.update(0.1);
  }

  return 0;
}
