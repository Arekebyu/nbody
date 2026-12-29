#include "octree.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <omp.h>
#include <tuple>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64)
  #if defined(__BMI2__)
    #include <immintrin.h>
    #define HAS_HARDWARE_PDEP 1
  #endif
#endif

namespace {

constexpr int RADIX_BITS = 8;
constexpr int BUCKETS = 1 << RADIX_BITS;
constexpr int MASK = BUCKETS - 1;
constexpr size_t CACHE_LINE = 64;

struct alignas(CACHE_LINE) ThreadBuffer {
  size_t count[BUCKETS];
};

inline uint64_t split_by_3(uint64_t x) {
  x &= 0x1FFFFFULL;
  x = (x | (x << 32)) & 0x001F00000000FFFFULL; // shift first 5 bits by 16
  x = (x | (x << 16)) & 0x001F0000FF0000FFULL; // shift first 5, remaining 8 by 8
  x = (x | (x << 8))  & 0x100F00F00F00F00FULL; // shift first 4, 4, 4 ... by 4
  x = (x | (x << 4))  & 0x10c30c30c30c30c3ULL; // ... by 2
  x = (x | (x << 2))  & 0x1249249249249249ULL; // ... by 1
  return x;
}

inline uint64_t encode(uint64_t mx, uint64_t my, uint64_t mz) {
#if defined(HAS_HARDWARE_PDEP)
  constexpr uint64_t mask_z = 0x1249249249249249ULL;
  constexpr uint64_t mask_y = mask_z << 1;
  constexpr uint64_t mask_x = mask_z << 2;

  return _pdep_u64(mx, mask_x) | _pdep_u64(my, mask_y) | _pdep_u64(mz, mask_z);
#else
  return (split_by_3(mx) << 2) | (split_by_3(my) << 1) | split_by_3(mz);
#endif
}

inline int8_t delta(int i, int j, uint64_t key_i, const uint64_t* keys, int N) {
  if (j >= N || j < 0) {
    return -1;
  }
  uint64_t matching = key_i ^ keys[j];
  if (matching == 0) {
    return 64 + std::__countl_zero(static_cast<uint64_t>(i ^ j));
  }
  return std::__countl_zero(matching);
}

inline double compute_bounds(int n, const std::vector<double>& x,
                             const std::vector<double>& y,
                             const std::vector<double>& z,
                             double min_pos[3], double max_pos[3]) {
  min_pos[0] = std::numeric_limits<double>::max();
  min_pos[1] = std::numeric_limits<double>::max();
  min_pos[2] = std::numeric_limits<double>::max();
  max_pos[0] = - std::numeric_limits<double>::max();
  max_pos[1] = - std::numeric_limits<double>::max();
  max_pos[2] = - std::numeric_limits<double>::max();

#pragma omp parallel for reduction(max : max_pos[0 : 3]) reduction(min : min_pos[0 : 3])
  for (int i = 0; i < n; ++i) {
    if (min_pos[0] > x[i]) min_pos[0] = x[i];
    if (min_pos[1] > y[i]) min_pos[1] = y[i];
    if (min_pos[2] > z[i]) min_pos[2] = z[i];
    if (max_pos[0] < x[i]) max_pos[0] = x[i];
    if (max_pos[1] < y[i]) max_pos[1] = y[i];
    if (max_pos[2] < z[i]) max_pos[2] = z[i];
  }

  return std::max({max_pos[0] - min_pos[0], max_pos[1] - min_pos[1], max_pos[2] - min_pos[2]});
}

inline void construct_morton_keys(int n, const std::vector<double>& x,
                                  const std::vector<double>& y,
                                  const std::vector<double>& z,
                                  const double min_pos[3], double max_extent,
                                  std::vector<uint64_t>& keys) {
#pragma omp parallel for simd
  for (int i = 0; i < n; ++i) {
    constexpr double scale = (1u << 21) - 1;
    uint64_t mx = static_cast<uint64_t>(std::clamp(((x[i] - min_pos[0]) / max_extent) * scale, 0.0, scale));
    uint64_t my = static_cast<uint64_t>(std::clamp(((y[i] - min_pos[1]) / max_extent) * scale, 0.0, scale));
    uint64_t mz = static_cast<uint64_t>(std::clamp(((z[i] - min_pos[2]) / max_extent) * scale, 0.0, scale));
    keys[i] = encode(mx, my, mz);
  }
}

inline void radix_sort_particles(size_t n, int max_threads,
                                 std::vector<uint64_t>& keys,
                                 std::vector<double>& m,
                                 std::vector<double>& x,
                                 std::vector<double>& y,
                                 std::vector<double>& z,
                                 std::vector<double>& vx,
                                 std::vector<double>& vy,
                                 std::vector<double>& vz) {
  std::vector<uint64_t> temp_keys(n);
  std::vector<double> temp_m(n);
  std::vector<double> temp_x(n);
  std::vector<double> temp_y(n);
  std::vector<double> temp_z(n);
  std::vector<double> temp_vx(n);
  std::vector<double> temp_vy(n);
  std::vector<double> temp_vz(n);

  std::vector<ThreadBuffer> thread_hist(max_threads);
  std::vector<ThreadBuffer> thread_offset(max_threads);

#pragma omp parallel
  {
    // todo! only sort keys-idx pairs.
    const int tid = omp_get_thread_num();
    const int num_threads = omp_get_num_threads();
    const size_t chunk_size = (n + num_threads - 1) / num_threads;
    const size_t start = std::min(tid * chunk_size, n);
    const size_t end = std::min(start + chunk_size, n);

    for (int pass = 0; pass < (64 / RADIX_BITS); ++pass) {
      const int shift = pass * RADIX_BITS;

      std::memset(thread_hist[tid].count, 0, sizeof(size_t) * BUCKETS);
      for (size_t i = start; i < end; ++i) {
        thread_hist[tid].count[(keys[i] >> shift) & MASK]++;
      }

#pragma omp barrier

#pragma omp single
      {
        size_t running_total = 0;
        for (int b = 0; b < BUCKETS; ++b) {
          for (int t = 0; t < num_threads; ++t) {
            thread_offset[t].count[b] = running_total;
            running_total += thread_hist[t].count[b];
          }
        }
      }

      size_t local_pos[BUCKETS];
      std::memcpy(local_pos, thread_offset[tid].count, sizeof(size_t) * BUCKETS);

      for (size_t i = start; i < end; ++i) {
        const uint64_t k = keys[i];
        const uint64_t digit = (k >> shift) & MASK;
        const size_t dest = local_pos[digit]++;

        temp_keys[dest] = k;
        temp_m[dest] = m[i];
        temp_x[dest] = x[i];
        temp_y[dest] = y[i];
        temp_z[dest] = z[i];
        temp_vx[dest] = vx[i];
        temp_vy[dest] = vy[i];
        temp_vz[dest] = vz[i];
      }

#pragma omp barrier

#pragma omp single
      {
        std::swap(keys, temp_keys);
        std::swap(m, temp_m);
        std::swap(x, temp_x);
        std::swap(y, temp_y);
        std::swap(z, temp_z);
        std::swap(vx, temp_vx);
        std::swap(vy, temp_vy);
        std::swap(vz, temp_vz);
      }
    }
  }
}

inline void build_radix_tree(int n, const std::vector<uint64_t>& keys,
                             std::vector<std::tuple<int64_t, int64_t>>& interval,
                             std::vector<int>& internal_parent,
                             std::vector<int>& leaf_parent,
                             std::vector<int>& d_node) {
#pragma omp parallel for
  // 1-1 translation of algorithm presented in paper.
  for (int i = 0; i < n - 1; ++i) {
    uint64_t key_i = keys[i];
    // compute and store previous + current deltas.
    int d_p = delta(i, i - 1, key_i, keys.data(), n);
    int d_n = delta(i, i + 1, key_i, keys.data(), n);

    // d determines direction of interval (1 means beginning of interval, -1 = end)
    // this works because if number of bits shared by current and prior 
    // is greater than current and next, then the interval at the current 
    // includes the current but not the next, and hence ends at current.
    int d = d_n > d_p ? 1 : -1;

    // d_min is the longest commmon prefix between i and neighbour outside [i-1, i+1]
    // lower bound on prefix length
    int d_min = d_n > d_p ? d_p : d_n;

    // l_max is an upper bound for the interval
    // we use galloping search to do this 
    int l_max = 2;
    while (delta(i, i + l_max * d, key_i, keys.data(), n) > d_min) {
      l_max *= 2;
    }
    
    // l is the length of the range (from i to j)
    // obtained with binary search
    int l = 0;
    for (int t = l_max / 2; t > 0; t /= 2) {
      if (delta(i, i + (l + t) * d, key_i, keys.data(), n) > d_min) {
        l += t;
      }
    }
    
    // get other end of the interval
    int j = i + l * d;

    // d_node is the num of shared bits inside all prefix shared by all keys in [i, j]
    // memoized for usage in aggregation.
    d_node[i] = delta(i, j, key_i, keys.data(), n);

    // s keeps track of the offset from i/j to split range (when node splits into two)
    // compute the longest offset from the start of the interval that has 
    // more shared bits than the current with the end of the interval.
    int s = 0;
    int t = l;
    do {
      t = (t + 1) / 2;
      if (delta(i, i + static_cast<int>(s + t) * d, key_i, keys.data(), n) > d_node[i]) {
        s += t;
      }
    } while (t > 1);
    // gamma is the split range of the interval. [i, j] -> [i, gamma], [gamma, j]
    int gamma = i + s * d + std::min(d, static_cast<int>(0));

    // if leaf then interval is of size => i = j+1
    // if a leaf, we NOT the bits and hence obtaining a negative.
    int left = std::min(i, j) == gamma ? ~gamma : gamma;
    int right = std::max(i, j) == gamma + 1 ? ~(gamma + 1) : gamma + 1;

    // distinguish between inner/leaf nodes by negative or positive.
    if (left < 0)
      leaf_parent[~left] = i;
    else
      internal_parent[left] = i;

    if (right < 0)
      leaf_parent[~right] = i;
    else
      internal_parent[right] = i;

    interval[i] = std::tuple(left, right);
  }
}

inline void aggregate_nodes(int n, double max_extent,
                            const std::vector<double>& m,
                            const std::vector<double>& x,
                            const std::vector<double>& y,
                            const std::vector<double>& z,
                            const std::vector<std::tuple<int64_t, int64_t>>& interval,
                            const std::vector<int>& internal_parent,
                            const std::vector<int>& leaf_parent,
                            const std::vector<int>& d_node,
                            std::vector<double>& node_mass,
                            std::vector<double>& node_x,
                            std::vector<double>& node_y,
                            std::vector<double>& node_z,
                            std::vector<double>& node_size) {
  std::vector<std::atomic<int>> visited(n - 1);

#pragma omp parallel for schedule(static)
  for (int leaf_idx = 0; leaf_idx < n; ++leaf_idx) {
    int curr = leaf_parent[leaf_idx];
    // leaf to root traversal
    while (curr != -1) {
      // if not visited, then don't do anything
      int prev = visited[curr].fetch_add(1, std::memory_order_acq_rel);
      if (prev == 0) {
        break;
      }
      // since prev !=0 (it equals 1 instead now)
      // we can aggregate the left and right children's values.

      // type is a tuple<int,int>
      auto [left, right] = interval[curr];

      double m_l = (left < 0) ? m[~left] : node_mass[left];
      double x_l = (left < 0) ? x[~left] : node_x[left];
      double y_l = (left < 0) ? y[~left] : node_y[left];
      double z_l = (left < 0) ? z[~left] : node_z[left];

      double m_r = (right < 0) ? m[~right] : node_mass[right];
      double x_r = (right < 0) ? x[~right] : node_x[right];
      double y_r = (right < 0) ? y[~right] : node_y[right];
      double z_r = (right < 0) ? z[~right] : node_z[right];

      double m_tot = m_l + m_r;
      double inv_m = (m_tot > std::numeric_limits<double>::epsilon()) ? (1.0 / m_tot) : 0.0;

      node_mass[curr] = m_tot;
      node_x[curr] = (m_l * x_l + m_r * x_r) * inv_m;
      node_y[curr] = (m_l * y_l + m_r * y_r) * inv_m;
      node_z[curr] = (m_l * z_l + m_r * z_r) * inv_m;

      // get node level in octree
      node_size[curr] = max_extent / static_cast<double>(1ULL << ((d_node[curr] - 1) / 3));

      curr = internal_parent[curr];
    }
  }
}

inline void accumulate_force(double dx, double dy, double dz,
                             double softened_sq, double mass, double G,
                             double& ax, double& ay, double& az) {
  double inv_dist = 1.0f / std::sqrt(softened_sq);
  double inv_dist3 = inv_dist * inv_dist * inv_dist;
  double factor = G * mass * inv_dist3;

  ax += dx * factor;
  ay += dy * factor;
  az += dz * factor;
}

inline void compute_forces(int n, double theta, double eps, double G,
                           const std::vector<double>& m,
                           const std::vector<double>& x,
                           const std::vector<double>& y,
                           const std::vector<double>& z,
                           const std::vector<std::tuple<int64_t, int64_t>>& interval,
                           const std::vector<double>& node_mass,
                           const std::vector<double>& node_x,
                           const std::vector<double>& node_y,
                           const std::vector<double>& node_z,
                           const std::vector<double>& node_size,
                           std::vector<double>& acc_x,
                           std::vector<double>& acc_y,
                           std::vector<double>& acc_z) {
  const int root = 0;
  const double theta_sq = theta * theta;
  const double eps_sq = eps * eps;

#pragma omp parallel for schedule(dynamic, 64)
  for (int p = 0; p < n; ++p) {
    double px = x[p], py = y[p], pz = z[p];
    double ax = 0.0, ay = 0.0, az = 0.0;

    int stack[64];
    int sp = 0;
    stack[sp++] = root;

    while (sp > 0) {
      int curr = stack[--sp];

      if (curr < 0) {
        int j = ~curr;
        if (j == p) continue;

        double dx = x[j] - px;
        double dy = y[j] - py;
        double dz = z[j] - pz;
        double dist_sq = dx * dx + dy * dy + dz * dz + eps_sq;

        accumulate_force(dx, dy, dz, dist_sq, m[j], G, ax, ay, az);
      } else {
        double dx = node_x[curr] - px;
        double dy = node_y[curr] - py;
        double dz = node_z[curr] - pz;
        // leaf nodes softened in accumulation
        double dist_sq = dx * dx + dy * dy + dz * dz;

        double s = node_size[curr];

        if (dist_sq > std::numeric_limits<double>::epsilon() && 
            (s * s) < (theta_sq * dist_sq)) {
          accumulate_force(dx, dy, dz, dist_sq + eps_sq, node_mass[curr], G, ax, ay, az);
        } else {
          auto [left, right] = interval[curr];
          stack[sp++] = left;
          stack[sp++] = right;
        }
      }
    }
    acc_x[p] = ax;
    acc_y[p] = ay;
    acc_z[p] = az;
  }
}

inline void integrate_particles(size_t n, double dt,
                                const std::vector<double>& acc_x,
                                const std::vector<double>& acc_y,
                                const std::vector<double>& acc_z,
                                std::vector<double>& vx,
                                std::vector<double>& vy,
                                std::vector<double>& vz,
                                std::vector<double>& x,
                                std::vector<double>& y,
                                std::vector<double>& z) {
#pragma omp parallel for simd
  for (size_t i = 0; i < n; ++i) {
    vx[i] += acc_x[i] * dt;
    vy[i] += acc_y[i] * dt;
    vz[i] += acc_z[i] * dt;
    x[i] += vx[i] * dt;
    y[i] += vy[i] * dt;
    z[i] += vz[i] * dt;
  }
}

} // namespace

Tree::Tree(std::vector<double> m, std::vector<double> x, std::vector<double> y, std::vector<double> z,
           std::vector<double> vx, std::vector<double> vy, std::vector<double> vz)
  : m{m}, x{x}, y{y}, z{z}, vx{vx}, vy{vy}, vz{vz} {
  this->n = m.size();
  this->keys = std::vector<uint64_t>(n);
  this->acc_x = std::vector<double>(n);
  this->acc_y = std::vector<double>(n);
  this->acc_z = std::vector<double>(n);
}

void Tree::sort_agg() {
  if (n <= 1) return;
  const int max_threads = omp_get_max_threads();

  double min_pos[3];
  double max_pos[3];
  double max_extent = compute_bounds(n, x, y, z, min_pos, max_pos);

  construct_morton_keys(n, x, y, z, min_pos, max_extent, keys);

  radix_sort_particles(n, max_threads, keys, m, x, y, z, vx, vy, vz);

  std::vector<std::tuple<int64_t, int64_t>> interval(n - 1);
  std::vector<int> internal_parent(n - 1, -1);
  std::vector<int> leaf_parent(n);
  std::vector<int> d_node(n - 1);

  build_radix_tree(n, keys, interval, internal_parent, leaf_parent, d_node);

  std::vector<double> node_mass(n - 1);
  std::vector<double> node_x(n - 1), node_y(n - 1), node_z(n - 1);
  std::vector<double> node_size(n - 1);

  aggregate_nodes(n, max_extent, m, x, y, z, interval, internal_parent,
                  leaf_parent, d_node, node_mass, node_x, node_y, node_z, node_size);

  compute_forces(n, theta, eps, G, m, x, y, z, interval,
                 node_mass, node_x, node_y, node_z, node_size, acc_x, acc_y, acc_z);
}

void Tree::update(double dt) {
  // omp_set_num_threads(1);
  sort_agg();
  integrate_particles(n, dt, acc_x, acc_y, acc_z, vx, vy, vz, x, y, z);
}
