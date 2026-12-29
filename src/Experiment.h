#pragma once
#include "PhysicsEngine.h"
#include <array>
#include <string_view>

namespace Physica {
constexpr float width = 960, height = 720;
constexpr float pixelsPerMetre = 100;
constexpr float step = 1.0f / 120;
constexpr float joule = pixelsPerMetre * pixelsPerMetre;
enum class Scene { Sandbox, Projectile, Collision, Spring };
constexpr std::array<std::string_view, 4> scenes{"sandbox", "projectile", "collision", "spring"};
constexpr std::array<std::string_view, 3> methods{"euler", "semi", "verlet"};

PhysicsEngine experiment(Scene scene, IntegrationMethod method);
void advance(PhysicsEngine& engine);
std::vector<Vector2D> predict(const PhysicsEngine& engine, size_t selected, Vector2D velocity);
} // namespace Physica
