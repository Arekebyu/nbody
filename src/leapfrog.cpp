#include "leapfrog.h"
#include <vector>

void compute_acceleration(std::vector<Body> &bodies, std::vector<Vec3d> &acc){
  size_t n = bodies.size();
  for (size_t i = 0 ; i < n ; ++i) {
    for (size_t j = i + 1 ; j < n; ++j){
      Vec3d force = Body::Force(bodies[i], bodies[j]);
      // F = \frac{Gm_1m_2r}{r^3}. our original "force" doesn't have m_1m_2.
      acc[i] = acc[i] - force * bodies[j].mass;
      // opposite but equal magnitude
      acc[j] = acc[j] + force * bodies[i].mass;
    }
  }
}

void Leapfrog(std::vector<Body> bodies, double dt){
  std::vector<Vec3d> acceleration;
  acceleration.reserve(bodies.size());
  compute_acceleration(bodies, acceleration);
  for(size_t i = 0 ; i < bodies.size(); ++i) {
    bodies[i].vel = bodies[i].vel + acceleration[i] * dt;
    bodies[i].pos = bodies[i].pos + bodies[i].vel * dt;
  }
}

