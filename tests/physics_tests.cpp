#include "Experiment.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace Physica;

void near(float value, float expected, float tolerance, const char* name) {
    if (!std::isfinite(value) || std::abs(value - expected) > tolerance) {
        std::cerr << name << ": expected " << expected << ", got " << value << '\n';
        throw std::runtime_error(name);
    }
}

int main() {
    for (int i = 0; i < 3; ++i) {
        auto world = experiment(Scene::Projectile, static_cast<IntegrationMethod>(i));
        auto body = world.getObjects()[0];
        float initial = world.getTotalEnergy();
        for (int t = 0; t < 120; ++t) advance(world);
        near(body->position.x, 440, 0.01f, "horizontal launch");
        float offset[] = {-490 * step, 490 * step, 0};
        near(body->position.y, 170 + offset[i], 0.01f, "integrator at apex");
        if (i == 2) near(world.getTotalEnergy() / initial, 1, 0.0001f, "flight energy");
        world.gravityEnabled = false;
        near(world.getTotalPotentialEnergy(), 0, 0, "gravity disabled");
    }
    auto elastic = experiment(Scene::Collision, IntegrationMethod::Verlet);
    auto a = elastic.getObjects()[0];
    auto b = elastic.getObjects()[1];
    auto path = predict(elastic, 0, a->velocity);
    near(a->position.x, 240, 0, "prediction leaves scene untouched");
    for (int i = 0; i < 240; ++i) advance(elastic);
    near(a->velocity.x, -200, 0.001f, "elastic impulse");
    near(a->mass * a->velocity.x + b->mass * b->velocity.x, 0, 0.001f, "momentum");
    near(elastic.getTotalEnergy() / joule, 3, 0.0001f, "elastic energy");
    near(a->position.x, path.at(40).x, 0, "prediction includes collision");
    a->position = b->position;
    elastic.handleCollisions();
    near(Vector2D::distance(a->position, b->position), a->radius + b->radius, 0.001f, "coincident centres");
    a->position.x = 2;
    a->velocity.x = 200;
    elastic.handleBoundaryCollisions(width, height);
    near(a->velocity.x, 200, 0, "moving away from wall");
    auto spring = experiment(Scene::Spring, IntegrationMethod::Verlet);
    for (int i = 0; i < 2400; ++i) {
        advance(spring);
        near(spring.getTotalEnergy() / joule, 40.5f, 0.01f, "spring energy over 20 s");
    }
    try {
        elastic.addObject(std::make_shared<PhysicsObject>(Vector2D{}, 0));
        throw std::runtime_error("zero mass accepted");
    } catch (const std::invalid_argument&) {}
}
