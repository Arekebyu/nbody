#include <cstddef>
#include <cstdlib>
#include <random>
#include "leapfrog.h"
#include "structs.hpp"
#include <vector>

Body random_body(double radius,
    std::mt19937 randomizer) {
  double params[7]{};

  for(size_t i = 0; i < 7; ++i) {
    params[i] = randomizer();
  }

  return Body{
    params[0],
    Vec3d{params[1], params[2], params[3]},
    Vec3d{params[4], params[5], params[6]}
  };
}

int main() {
  const size_t NUM_BODIES = 1000000;
  const double RADIUS = 100.0;

  std::vector<Body> bodies;
  bodies.reserve(NUM_BODIES);

  std::mt19937 engine(42);

  for(size_t i = 0 ; i < NUM_BODIES; ++i){
    bodies[i] = random_body(RADIUS, engine);
  }


  for(size_t i = 0 ; i < 65536; ++i) {
    Leapfrog(bodies, 0.5);
  }
  
  return 0;
}
