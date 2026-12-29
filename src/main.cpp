#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <random>
#include <vector>
#include "octree.hpp"
// #include <cfenv>

int main() {

// #if defined(__linux__) && defined(__GLIBC__)
//     feenableexcept(FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW);
// #endif
  const size_t NUM_BODIES = 1e4;
  const double RADIUS = 100.0;
  const int NUM_FRAMES = 240;

  std::mt19937 engine(42);
  std::uniform_real_distribution<double> dist(0.0, RADIUS);

  auto make_vec = [&](double scale = 1.0, double base = 0.0) {
    std::vector<double> v(NUM_BODIES);
    std::generate(v.begin(), v.end(), [&] { return dist(engine) * scale + base; });
    return v;
  };

  Tree simulation(
      make_vec(30.0, 30.0),
      make_vec(20.0), make_vec(20.0), make_vec(20.0),
      make_vec(), make_vec(), make_vec()
      );
  //
  // for(int i = 0 ; i < NUM_BODIES; ++i){
  //   if (simulation.m[i] < 1.0){
  //     std::cout<<simulation.m[i] << '\n';
  //   }
  // }

  for(size_t i = 0 ; i < NUM_FRAMES; ++i) {
    simulation.update(0.1);
    // std::cout<< simulation.vx[0]<<", "<<simulation.vx[1]<<'\n';
  }

  return 0;
}
