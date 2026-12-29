#include "Experiment.h"
#include <cmath>
#include <stdexcept>

using namespace Physica;

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void near(float actual, float expected, const char* message) {
    check(std::abs(actual - expected) < 0.0002f, message);
}

PhysicsEngine emptyWorld() {
    PhysicsEngine world;
    world.gravityEnabled = false;
    world.airResistanceCoefficient = 0;
    return world;
}

std::shared_ptr<PhysicsObject> ball(PhysicsEngine& world, Vector2D position, Vector2D velocity) {
    auto body = std::make_shared<PhysicsObject>(position, 1);
    body->radius = 10;
    body->velocity = velocity;
    body->friction = 0;
    body->restitution = 1;
    world.addObject(body);
    return body;
}

void crossing(IntegrationMethod method) {
    auto world = experiment(Scene::Collision, method);
    auto a = world.getObjects()[0], b = world.getObjects()[1];
    a->mass = b->mass = 1;
    a->radius = b->radius = 20;
    a->velocity = {2400, 0};
    b->velocity = {-2400, 0};
    const float dt = 1.f / 15;
    world.update(dt);
    check(world.getContacts().empty(), "impact too early");

    auto discrete = world.snapshot();
    discrete.continuous = false;
    discrete.update(dt);
    check(discrete.getContacts().empty(), "discrete comparison should miss the crossing");
    near(discrete.getObjects()[0]->position.x, 560, "discrete crossing");

    world.update(dt);
    check(world.getContacts().size() == 1, "one impact per crossing");
    const auto& hit = world.getContacts().front();
    check(hit.a == 0 && hit.b == 1, "pair indices");
    near(hit.time, 0.025f, "impact time within second step");
    near(hit.positionA.x, 460, "first centre at contact");
    near(hit.positionB.x, 500, "second centre at contact");
    near(a->position.x, 360, "remaining drift after collision");
    near(b->position.x, 600, "second body's remaining drift");
    near(a->velocity.x + b->velocity.x, 0, "linear momentum");
    near(world.getTotalEnergy() / joule, 576, "elastic energy");
    world.update(dt);
    check(world.getContacts().empty(), "contacts reset between updates");
}

void kicks(IntegrationMethod method, float firstKick) {
    auto world = emptyWorld();
    world.setIntegrationMethod(method);
    auto body = ball(world, {50, 50}, {80, 0});
    body->addForce({20, 0});
    world.update(1, 100, 100);
    near(world.getContacts().at(0).time, 40 / (80 + firstKick), "drift velocity");
    near(body->position.x, 50 - firstKick, "drift distance");
    near(body->velocity.x, -60 - 2 * firstKick, "force applied once per step");
    near(body->forceAccumulator.x, 0, "external force cleared");
}

void circles() {
    auto world = emptyWorld();
    auto a = ball(world, {0, 50}, {100, 0});
    auto b = ball(world, {80, 62}, {-900, 0});
    b->isStatic = true;
    auto tangent = world.snapshot();
    tangent.getObjects()[1]->position.y = 70;
    tangent.update(1);
    check(tangent.getContacts().empty(), "grazing tangency carries no impulse");

    world.update(1);
    near(world.getContacts().at(0).time, 0.64f, "oblique time of impact");
    near(a->velocity.x, -28, "oblique x velocity");
    near(a->velocity.y, -96, "oblique y velocity");
    near(b->position.x, 80, "static obstacle did not move");

    a->position = {-1.e9f, 50};
    a->velocity = {2.e9f, 0};
    world.update(1);
    near(world.getContacts().at(0).positionA.x, 64, "long sweep preserves contact geometry");

    a->position = {65, 62};
    a->velocity = {-10, 0};
    world.update(1);
    near(a->position.x, 50, "overlap removed before drift");
    check(world.getContacts().empty(), "separating overlap must not rebound");

    world = emptyWorld();
    a = ball(world, {480, 360}, {360, 60});
    b = ball(world, {491, 420}, {-120, 60});
    a->radius = 16;
    b->radius = 45;
    a->restitution = 0;
    world.update(step);
    check(world.getContacts().size() == 1 && !world.eventLimitReached,
          "inelastic glancing contact must not repeat at zero time");
    near((a->velocity - b->velocity).dot(Vector2D{11, 60} / 61), 0, "inelastic normal speed");

    world = emptyWorld();
    world.continuous = false;
    ball(world, {10, 50}, {20, 0});
    ball(world, {45, 50}, {});
    world.update(1);
    near(world.getContacts().at(0).time, 1, "discrete hit recorded at end of step");
}

void walls() {
    auto world = emptyWorld();
    auto body = ball(world, {30, 50}, {-100, 0});
    ball(world, {70, 50}, {})->isStatic = true;
    world.update(1.1f, 100, 100);
    const auto& hits = world.getContacts();
    check(hits.size() == 3, "wall, circle and wall in one step");
    check(hits[0].b == Contact::wall && hits[1].b == 1 && hits[2].b == Contact::wall,
          "chronological contact order");
    near(hits[0].time, 0.2f, "first wall");
    near(hits[1].time, 0.6f, "circle after wall");
    near(hits[2].time, 1, "second wall");
    near(hits[2].positionB.x, 0, "point on wall");
    near(body->position.x, 20, "remaining drift after three impacts");

    world.collisionsEnabled = false;
    body->position = {50, 50};
    body->velocity = {80, 80};
    world.update(0.5f, 100, 100);
    check(hits.size() == 2, "both corner faces at step endpoint");
    near(hits[0].time, hits[1].time, "corner impact times");
    near(body->velocity.x, -80, "corner x reflection");
    near(body->velocity.y, -80, "corner y reflection");

    body->velocity = {-10, 50};
    body->restitution = 0;
    world.update(1, 100, 100);
    near(body->velocity.x, -9.5f, "resting floor friction");
    world.update(1, 100, 100);
    check(hits.empty(), "resting contact must not repeat");
    near(body->position.y, 90, "resting height");

    body->restitution = 1;
    body->velocity = {100000, 0};
    world.update(1, 100, 100);
    check(world.eventLimitReached && hits.size() == PhysicsEngine::maxImpacts, "bounded impact budget");
    check(body->position.x >= 10 && body->position.x <= 90, "stop at a safe position");
    world.boundaryEnabled = false;
    world.update(1, 100, 100);
    check(!world.eventLimitReached && hits.empty(), "event budget and contacts reset");
    check(std::abs(body->position.x) > 100, "disabled boundaries");
}
} // namespace

int main() {
    for (auto method : {IntegrationMethod::Euler, IntegrationMethod::SemiImplicitEuler,
                        IntegrationMethod::Verlet}) {
        crossing(method);
    }
    kicks(IntegrationMethod::Euler, 0);
    kicks(IntegrationMethod::SemiImplicitEuler, 20);
    kicks(IntegrationMethod::Verlet, 10);
    circles();
    walls();
}
