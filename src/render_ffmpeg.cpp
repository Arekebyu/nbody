#include <cstdio>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <random>
#include "octree.hpp"

int main() {
    const size_t NUM_BODIES = 1e2;
    const double RADIUS = 100.0;

    const int W = 800, H = 800, FPS = 60, FRAMES = 600;
    const double dt = 0.01;

    std::mt19937 engine(42);
    std::uniform_real_distribution<double> dist(0.0, RADIUS);

    auto make_vec = [&](double scale = 1.0) {
      std::vector<double> v(NUM_BODIES);
      std::generate(v.begin(), v.end(), [&] { return dist(engine) * scale; });
      return v;
    };

    Tree tree(
        make_vec(7000),
        make_vec(20.0), make_vec(20.0), make_vec(20.0),
        make_vec(), make_vec(), make_vec()
      );

    std::vector<uint8_t> fb(W * H * 4);

    // "-y" overwrites output.mp4; yuv420p ensures broad player/browser compatibility
    const char* cmd =
        "ffmpeg -y -f rawvideo -vcodec rawvideo -pix_fmt rgba "
        "-s 800x800 -r 60 -i - "
        "-c:v libx264 -preset fast -crf 18 -pix_fmt yuv420p output.mp4";

    FILE* pipe = popen(cmd, "w");
    if (!pipe) return 1;

    const float scale = 0.2f; // world units -> pixels
    for (int f = 0; f < FRAMES; ++f) {
        tree.update(dt);
        std::fill(fb.begin(), fb.end(), 0);

        // Simple orthographic projection onto the XY plane
        for (size_t i = 0; i < tree.n; ++i) {
            int px = static_cast<int>(tree.x[i] * scale);
            int py = static_cast<int>(tree.y[i] * scale);
            if (px >= 0 && px < W && py >= 0 && py < H) {
                size_t idx = (py * W + px) * 4;
                int col = 1.0 / (1.0 + std::exp(-tree.z[i]/120.0)) * 255;
                fb[idx + 0] = col; // R
                fb[idx + 1] = 255; // G
                fb[idx + 2] = 255; // B
                fb[idx + 3] = 255; // A
            }
        }
        fwrite(fb.data(), 1, fb.size(), pipe);
    }
    pclose(pipe);
}
