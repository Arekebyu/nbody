#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <random>
#include <vector>
#include "state.hpp"

int main() {
  const size_t NUM_BODIES = 2560;
  const double RADIUS = 100.0;

  std::vector<double> m(NUM_BODIES);
  std::vector<double> x(NUM_BODIES);
  std::vector<double> y(NUM_BODIES);
  std::vector<double> z(NUM_BODIES);
  std::vector<double> vx(NUM_BODIES);
  std::vector<double> vy(NUM_BODIES);
  std::vector<double> vz(NUM_BODIES);
  

  std::mt19937 engine(42);
  std::uniform_real_distribution<double> real_dist(0.0, RADIUS);

  auto random = [&]() {return real_dist(engine);};
  auto massrandom = [&]() {return real_dist(engine) * 30.0;};
  std::generate(m.begin(), m.end(), massrandom);
  std::generate(x.begin(), x.end(), random);
  std::generate(y.begin(), y.end(), random);
  std::generate(z.begin(), z.end(), random);
  std::generate(vx.begin(), vx.end(), random);
  std::generate(vy.begin(), vy.end(), random);
  std::generate(vz.begin(), vz.end(), random);

  state simulation = state{
    NUM_BODIES,
      m,
      x,
      y,
      z,
      vx,
      vy,
      vz
  };



  for(size_t i = 0 ; i < 128; ++i) {
    simulation.update_all(0.1);
  }

  return 0;
}
