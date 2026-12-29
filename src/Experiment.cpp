#include "Experiment.h"

namespace Physica {
PhysicsEngine experiment(Scene scene, IntegrationMethod method) {
    PhysicsEngine engine;
    engine.setIntegrationMethod(method);
    engine.energyReference = {0, height};
    engine.gravityEnabled = scene == Scene::Sandbox || scene == Scene::Projectile;
    if (scene != Scene::Sandbox) engine.airResistanceCoefficient = 0;

    auto ball = [&](Vector2D pos, Vector2D velocity, float mass) {
        auto obj = std::make_shared<PhysicsObject>(pos, mass);
        obj->velocity = velocity;
        obj->colorR = 0.28f;
        obj->colorG = 0.88f;
        obj->colorB = 0.79f;
        if (scene != Scene::Sandbox) obj->friction = 0;
        engine.addObject(obj);
        return obj;
    };
    switch (scene) {
    case Scene::Sandbox:
        ball({150, 220}, {220, -420}, 10);
        ball({530, 380}, {-150, -350}, 15)->colorR = 1;
        ball({740, 220}, {-230, 60}, 20)->colorB = 1;
        break;
    case Scene::Projectile:
        ball({80, 660}, {360, -980}, 1);
        break;
    case Scene::Collision: {
        auto a = ball({240, 360}, {200, 0}, 1);
        auto b = ball({720, 360}, {-100, 0}, 2);
        a->restitution = b->restitution = 1;
        a->label = "1 kg";
        b->label = "2 kg";
        b->radius = 28;
        b->colorR = 1;
        b->colorG = 0.61f;
        b->colorB = 0.33f;
        break;
    }
    case Scene::Spring: {
        auto bob = ball({780, 360}, {}, 1);
        bob->anchor = {480, 360};
        bob->springConstant = 9;
        break;
    }
    }
    return engine;
}

void advance(PhysicsEngine& engine) {
    engine.update(step);
    engine.handleBoundaryCollisions(width, height);
}

std::vector<Vector2D> predict(const PhysicsEngine& engine, size_t selected, Vector2D velocity) {
    auto simulation = engine.snapshot();
    auto obj = simulation.getObjects().at(selected);
    obj->velocity = velocity;
    std::vector<Vector2D> path{obj->position};
    for (int i = 1; i <= 300; ++i) {
        advance(simulation);
        if (i % 6 == 0) path.push_back(obj->position);
    }
    return path;
}
} // namespace Physica
