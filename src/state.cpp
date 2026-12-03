#include "state.hpp"
#include <cmath>
#include <limits>
#include <omp.h>

void state::update_all(double dt){
  std::vector<double> ax(particles, 0.0);
  std::vector<double> ay(particles, 0.0);
  std::vector<double> az(particles, 0.0);

// #pragma omp parallel for 
  for(size_t i = 0 ; i < particles; ++i) {
    for(size_t j = 0 ; j < particles; ++j) {
      // calculate r_i - r_j
      const double dx = x[i] - x[j];
      const double dy = y[i] - y[j];
      const double dz = z[i] - z[j];

      // a_i = \frac{Gm_j\hat{r}}{\vec{r}^2}
      // explicitly do these steps because pow doesn't vectorize in c++
      double denominator = dx * dx + dy * dy + dz * dz + std::numeric_limits<double>::epsilon();
      denominator = 1.0 / std::sqrt(denominator);
      denominator = denominator * denominator * denominator;

      double factor = G / denominator;
      ax[i] -= m[j] * dx * factor;
      ay[i] -= m[j] * dy * factor;
      az[i] -= m[j] * dz * factor;

      // rather than reducing the steps to N(N+1)/2, we opt to compute the N^2 operations
      // This allows us to ignore race conditions and instead turn this into an embarassingly paralel map.
      // ax[j] += m[i] * dx * factor;
      // ay[j] += m[i] * dy * factor;
      // az[j] += m[i] * dz * factor;
    }
  }

  // leapfrog computation
  for(size_t i = 0 ; i < particles; ++i) {
    vx[i] += ax[i] * dt;
    vy[i] += ay[i] * dt;
    vz[i] += az[i] * dt;
    x[i] += vx[i] * dt;
    y[i] += vy[i] * dt;
    z[i] += vz[i] * dt;
  }
}
