#include "raylib.h"
#include "octree.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace {

constexpr int NUM_BODIES = 1000;
constexpr double RADIUS  = 10.0;
constexpr double DT      = 0.01;

Tree make_simulation(int n, double radius, unsigned seed) {
    std::mt19937 engine(seed);
    std::uniform_real_distribution<double> dist(-radius, radius);
    std::uniform_real_distribution<double> mass_dist(0.5, 1280);

    auto make_vec = [&](auto& d) {
        std::vector<double> v(n);
        std::generate(v.begin(), v.end(), [&] { return d(engine); });
        return v;
    };

    return Tree(
        make_vec(mass_dist),                  // m
        make_vec(dist), make_vec(dist), make_vec(dist), // x, y, z
        std::vector<double>(n, 0.0),          // vx
        std::vector<double>(n, 0.0),          // vy
        std::vector<double>(n, 0.0)           // vz
    );
}

// Simple spherical orbit camera driven by left-mouse drag + scroll wheel
struct OrbitCamera {
    float yaw      = 0.7f;
    float pitch    = 0.4f;
    float distance = 90.0f;
    Vector3 target = { 0.0f, 0.0f, 0.0f };

    void update(Camera3D& cam) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            Vector2 delta = GetMouseDelta();
            yaw   -= delta.x * 0.005f;
            pitch  = std::clamp(pitch + delta.y * 0.005f, -1.5f, 1.5f);
        }
        distance = std::clamp(distance - GetMouseWheelMove() * 4.0f, 5.0f, 500.0f);

        cam.position.x = target.x + distance * std::cos(pitch) * std::sin(yaw);
        cam.position.y = target.y + distance * std::sin(pitch);
        cam.position.z = target.z + distance * std::cos(pitch) * std::cos(yaw);
        cam.target     = target;
    }
};

} // namespace

int main() {
    Tree simulation = make_simulation(NUM_BODIES, RADIUS, 42);

    const int screen_w = 1280;
    const int screen_h = 720;
    InitWindow(screen_w, screen_h, "Barnes-Hut Octree");
    SetTargetFPS(60);

    Camera3D camera = {};
    camera.up         = { 0.0f, 1.0f, 0.0f };
    camera.fovy       = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    OrbitCamera orbit;
    orbit.update(camera);

    bool paused      = false;
    bool show_grid   = true;
    bool use_spheres = false;

    while (!WindowShouldClose()) {
        // Input controls
        if (IsKeyPressed(KEY_SPACE)) paused      = !paused;
        if (IsKeyPressed(KEY_G))     show_grid   = !show_grid;
        if (IsKeyPressed(KEY_S))     use_spheres = !use_spheres;
        if (IsKeyPressed(KEY_R))     simulation  = make_simulation(NUM_BODIES, RADIUS, 42);

        orbit.update(camera);

        if (!paused) {
            simulation.update(DT);
        }

        BeginDrawing();
        ClearBackground(Color{ 10, 10, 16, 255 });

        BeginMode3D(camera);
        if (show_grid) DrawGrid(20, 5.0f);

        // Adjust these accessors to match your Tree class member/getter names
        const size_t n = simulation.x.size();
        for (size_t i = 0; i < n; ++i) {
            Vector3 pos = {
                static_cast<float>(simulation.x[i]),
                static_cast<float>(simulation.y[i]),
                static_cast<float>(simulation.z[i])
            };

            if (use_spheres) {
                DrawSphere(pos, 0.35f, SKYBLUE);
            } else {
                DrawPoint3D(pos, RAYWHITE);
            }
        }
        EndMode3D();

        // HUD overlay
        DrawFPS(12, 12);
        DrawText(paused ? "PAUSED" : "RUNNING", 12, 36, 20, paused ? YELLOW : GREEN);
        DrawText("[Space] Pause  [R] Reset  [G] Grid  [S] Spheres/Points  [LMB/Scroll] Camera",
                 12, screen_h - 28, 16, LIGHTGRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
