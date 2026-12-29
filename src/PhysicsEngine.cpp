#include "PhysicsEngine.h"
#include <cmath>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace Physica {

PhysicsEngine::PhysicsEngine()
    : gravity(0, 980.0f), // 980 pixels/s^2 (simulating 9.8 m/s^2)
      integrationMethod(IntegrationMethod::SemiImplicitEuler) {
}

PhysicsEngine PhysicsEngine::snapshot() const {
    PhysicsEngine copy = *this;
    for (auto& obj : copy.objects) {
        obj = std::make_shared<PhysicsObject>(*obj);
    }
    return copy;
}

void PhysicsEngine::reset() {
    clearObjects();
}

void PhysicsEngine::addObject(std::shared_ptr<PhysicsObject> object) {
    if (!object || (!object->isStatic && (!(object->mass > 0) || !std::isfinite(object->mass)))) {
        throw std::invalid_argument("Moving objects require a finite, positive mass");
    }
    objects.push_back(object);
}

void PhysicsEngine::removeObject(size_t index) {
    if (index < objects.size()) {
        objects.erase(objects.begin() + index);
        contacts.clear();
        eventLimitReached = false;
    }
}

void PhysicsEngine::clearObjects() {
    objects.clear();
    contacts.clear();
    eventLimitReached = false;
}

void PhysicsEngine::applyGravity() {
    for (auto& obj : objects) {
        if (!obj->isStatic) {
            obj->addForce(gravity * obj->mass);
        }
    }
}

void PhysicsEngine::applyFriction() {
    for (auto& obj : objects) {
        if (!obj->isStatic && obj->friction > 0.0f) {
            Vector2D frictionForce = obj->velocity * (-obj->friction);
            obj->addForce(frictionForce);
        }
    }
}

void PhysicsEngine::applyAirResistance(float coefficient) {
    for (auto& obj : objects) {
        if (!obj->isStatic && coefficient > 0.0f) {
            float speedSquared = obj->velocity.magnitudeSquared();
            if (speedSquared > 0.0001f) {
                Vector2D dragDirection = obj->velocity.normalized() * -1.0f;
                Vector2D dragForce = dragDirection * (coefficient * speedSquared);
                obj->addForce(dragForce);
            }
        }
    }
}

namespace {
using Bodies = std::vector<std::shared_ptr<PhysicsObject>>;
constexpr double noHit = std::numeric_limits<double>::infinity();

Vector2D velocity(const PhysicsObject& body) {
    return body.isStatic ? Vector2D{} : body.velocity;
}

// Solve |p + vt|² = r² for the entering root. The cross product form
// keeps grazing misses distinct from hits even on long, fast sweeps.
double circleTime(const PhysicsObject& a, const PhysicsObject& b) {
    const auto va = velocity(a), vb = velocity(b);
    const double vx = double(vb.x) - va.x, vy = double(vb.y) - va.y;
    const double x = double(b.position.x) - a.position.x;
    const double y = double(b.position.y) - a.position.y;
    const double r = double(a.radius) + b.radius;
    const double approach = -(x * vx + y * vy);
    // An inelastic impact can leave a few ulps of inward velocity when
    // stored in floats. Do not turn that roundoff into another impact.
    const double speedScale = std::abs(va.x) + std::abs(va.y) + std::abs(vb.x) + std::abs(vb.y);
    if (approach <= 4 * std::numeric_limits<float>::epsilon() * r * speedScale) return noHit;
    const double gap = x*x + y*y - r*r;
    if (gap <= 0) return 0;
    const double cross = x * vy - y * vx;
    const double speed2 = vx*vx + vy*vy;
    const double discriminant = r*r * speed2 - cross*cross;
    if (discriminant <= 0) return noHit;
    // Rationalize the numerator to avoid subtracting nearly equal numbers.
    return gap / (approach + std::sqrt(discriminant));
}

Vector2D normalBetween(const PhysicsObject& a, const PhysicsObject& b) {
    auto normal = (b.position - a.position).normalized();
    return normal.magnitudeSquared() == 0 ? Vector2D{1, 0} : normal;
}

void bounce(PhysicsObject& a, PhysicsObject& b, Vector2D normal) {
    const auto va = velocity(a), vb = velocity(b);
    const double x = normal.x, y = normal.y;
    const double closing = (double(va.x) - vb.x) * x + (double(va.y) - vb.y) * y;
    const double invA = a.getInverseMass(), invB = b.getInverseMass();
    const double restitution = std::min(a.restitution, b.restitution);
    const double change = (1 + restitution) * closing / (x*x + y*y);
    if (!a.isStatic) {
        const double delta = change * (invA / (invA + invB));
        a.velocity.x -= delta * x;
        a.velocity.y -= delta * y;
    }
    if (!b.isStatic) {
        const double delta = change * (invB / (invA + invB));
        b.velocity.x += delta * x;
        b.velocity.y += delta * y;
    }
}

// Correct pre-existing penetrations before sweeping. Discrete mode also
// resolves impulses here, after both integration kicks have completed.
void fixPairs(const Bodies& bodies, bool respond, float time = 0,
              std::vector<Contact>* contacts = nullptr) {
    for (size_t i = 0; i < bodies.size(); ++i) {
        auto& a = *bodies[i];
        if (a.shape != ShapeType::Circle) continue;
        for (size_t j = i + 1; j < bodies.size(); ++j) {
            auto& b = *bodies[j];
            if (b.shape != ShapeType::Circle || (a.isStatic && b.isStatic)) continue;
            const float overlap = a.radius + b.radius - Vector2D::distance(a.position, b.position);
            if (overlap <= 0) continue;
            const auto normal = normalBetween(a, b);
            const auto correction = normal * (overlap / (a.getInverseMass() + b.getInverseMass()));
            if (!a.isStatic) a.position -= correction * a.getInverseMass();
            if (!b.isStatic) b.position += correction * b.getInverseMass();
            if (respond && (velocity(a) - velocity(b)).dot(normal) > 0) {
                bounce(a, b, normal);
                if (contacts) contacts->push_back({time, i, j, a.position, b.position});
            }
        }
    }
}

void bounceWall(PhysicsObject& body, Vector2D side, float width, float height) {
    if (side.x) {
        body.position.x = side.x < 0 ? body.radius : width - body.radius;
        body.velocity.x *= -body.restitution;
    } else {
        body.position.y = side.y < 0 ? body.radius : height - body.radius;
        body.velocity.y *= -body.restitution;
        if (side.y > 0 && std::abs(body.velocity.y) < 10) {
            body.velocity.x *= 0.95f; // Resting friction along the floor
        }
    }
}

void fixWalls(const Bodies& bodies, float width, float height, bool respond,
              float time = 0, std::vector<Contact>* contacts = nullptr) {
    for (size_t i = 0; i < bodies.size(); ++i) {
        auto& body = *bodies[i];
        if (body.isStatic || body.shape != ShapeType::Circle) continue;
        auto clamp = [&](float& position, float& speed, float extent, Vector2D axis) {
            if (extent <= 2 * body.radius) {
                position = extent / 2;
                speed = 0;
                return;
            }
            const float bounded = std::clamp(position, body.radius, extent - body.radius);
            const float excess = position - bounded;
            position = bounded;
            if (respond && speed * excess > 0) {
                const auto side = excess > 0 ? axis : axis * -1;
                bounceWall(body, side, width, height);
                if (contacts) contacts->push_back({time, i, Contact::wall,
                    body.position, body.position + side * body.radius});
            }
        };
        clamp(body.position.x, body.velocity.x, width, {1, 0});
        clamp(body.position.y, body.velocity.y, height, {0, 1});
    }
}
} // namespace

void PhysicsEngine::update(float dt) {
    update(dt, 0, 0);
}

void PhysicsEngine::update(float dt, float width, float height) {
    contacts.clear();
    eventLimitReached = false;
    if (!(dt > 0) || !std::isfinite(dt)) return;
    const bool walls = boundaryEnabled && width > 0 && height > 0;
    if (continuous) {
        if (collisionsEnabled) fixPairs(objects, false);
        if (walls) fixWalls(objects, width, height, false);
    }

    if (gravityEnabled) applyGravity();
    applyFriction();
    applyAirResistance(airResistanceCoefficient);

    // Split each method around its single linear drift. Forces are sampled
    // once per step, regardless of how many impacts interrupt that drift.
    for (auto& obj : objects) {
        if (obj->isStatic) continue;
        obj->addForce((obj->anchor - obj->position) * obj->springConstant);
        obj->acceleration = obj->forceAccumulator * obj->getInverseMass();
        obj->clearForces();
        if (integrationMethod == IntegrationMethod::SemiImplicitEuler) {
            obj->velocity += obj->acceleration * dt;
        } else if (integrationMethod == IntegrationMethod::Verlet) {
            obj->velocity += obj->acceleration * (0.5f * dt);
        }
    }

    if (continuous) drift(dt, walls ? width : 0, walls ? height : 0);
    else move(dt);

    for (auto& obj : objects) {
        if (obj->isStatic) continue;
        if (integrationMethod == IntegrationMethod::Euler) {
            obj->velocity += obj->acceleration * dt;
        } else if (integrationMethod == IntegrationMethod::Verlet) {
            obj->velocity += obj->acceleration * (0.5f * dt);
        }
    }
    if (!continuous) {
        if (collisionsEnabled) fixPairs(objects, true, dt, &contacts);
        if (walls) fixWalls(objects, width, height, true, dt, &contacts);
    }
}

void PhysicsEngine::move(double dt, bool toImpact) {
    for (auto& obj : objects) {
        if (obj->isStatic) continue;
        const double dx = obj->velocity.x * dt, dy = obj->velocity.y * dt;
        const Vector2D displacement{float(dx), float(dy)};
        if (toImpact) {
            // Preserve the contact normal on long sweeps. Rounding the
            // displacement before adding it can lose an entire radius.
            obj->position = {float(obj->position.x + dx), float(obj->position.y + dy)};
        } else {
            obj->position += displacement;
        }
        if (integrationMethod == IntegrationMethod::Verlet) {
            // Re-evaluate just the spring term along the actual path.
            obj->acceleration -= displacement * (obj->springConstant * obj->getInverseMass());
        }
    }
}

void PhysicsEngine::drift(float dt, float width, float height) {
    double remaining = dt;
    // Rescan after each impulse, including at the end of the step. Ties
    // (e.g. both faces of a corner) then resolve at the same instant.
    while (true) {
        double next = noHit;
        size_t a = 0, b = Contact::wall;
        Vector2D side;
        for (size_t i = 0; i < objects.size(); ++i) {
            const auto& body = *objects[i];
            if (body.shape != ShapeType::Circle) continue;
            if (width > 0 && !body.isStatic) {
                auto checkWall = [&](float p, float v, float extent, Vector2D axis) {
                    if (v == 0 || extent <= 2 * body.radius) return;
                    const float bound = v > 0 ? extent - body.radius : body.radius;
                    const double t = std::max(0.0, (double(bound) - p) / v);
                    if (t < next) {
                        next = t;
                        a = i;
                        b = Contact::wall;
                        side = v > 0 ? axis : axis * -1;
                    }
                };
                checkWall(body.position.x, body.velocity.x, width, {1, 0});
                checkWall(body.position.y, body.velocity.y, height, {0, 1});
            }
            if (!collisionsEnabled) continue;
            for (size_t j = i + 1; j < objects.size(); ++j) {
                const auto& other = *objects[j];
                if (other.shape != ShapeType::Circle || (body.isStatic && other.isStatic)) continue;
                const double t = circleTime(body, other);
                if (t < next) {
                    next = t;
                    a = i;
                    b = j;
                }
            }
        }
        if (next > remaining) {
            move(remaining);
            return;
        }
        if (contacts.size() == maxImpacts) {
            // Stop at the last safe positions instead of tunneling through
            // an unchecked remainder in a trapped or very dense system.
            eventLimitReached = true;
            return;
        }
        move(next, true);
        remaining -= next;
        const float time = static_cast<float>(dt - remaining);
        auto& first = *objects[a];
        if (b == Contact::wall) {
            bounceWall(first, side, width, height);
            contacts.push_back({time, a, b, first.position, first.position + side * first.radius});
        } else {
            auto& second = *objects[b];
            bounce(first, second, normalBetween(first, second));
            contacts.push_back({time, a, b, first.position, second.position});
        }
    }
}

void PhysicsEngine::handleCollisions() {
    fixPairs(objects, true);
}

void PhysicsEngine::handleBoundaryCollisions(float width, float height) {
    if (boundaryEnabled) fixWalls(objects, width, height, true);
}

float PhysicsEngine::getTotalKineticEnergy() const {
    float total = 0.0f;
    for (const auto& obj : objects) {
        total += obj->getKineticEnergy();
    }
    return total;
}

float PhysicsEngine::getTotalPotentialEnergy() const {
    float total = 0.0f;
    Vector2D g = gravityEnabled ? gravity : Vector2D{};
    for (const auto& obj : objects) {
        total += obj->getPotentialEnergy(g, energyReference);
    }
    return total;
}

float PhysicsEngine::getTotalEnergy() const {
    return getTotalKineticEnergy() + getTotalPotentialEnergy();
}

} // namespace Physica
