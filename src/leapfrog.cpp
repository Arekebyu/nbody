#include "leapfrog.h"

void Leapfrog(std::vector<Body> bodies, double dt){
  for(Body body: bodies) {
    body.vel = body.vel + body.acc * dt;
    body.pos = body.pos + body.vel * dt;
  }
}

void compute_acceleration(std::vector<Body> &bodies){
  size_t n = bodies.size();
  for (size_t i = 0 ; i < n ; ++i) {
    for (size_t j = i + 1 ; j < n; ++j){
      Vec3d force = Body::Force(bodies[i], bodies[j]);
      // F = \frac{Gm_1m_2r}{r^3}. our original "force" doesn't have m_1m_2.
      bodies[i].acc = bodies[i].acc - force * bodies[j].mass;
      // opposite but equal magnitude
      bodies[j].acc = bodies[j].acc + force * bodies[i].mass;
    }
  }
}

