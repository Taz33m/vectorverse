#pragma once
#include "PhysicsObject.h"
#include <cstddef>
#include <vector>
#include <memory>

namespace Physica {

struct Contact {
    static constexpr size_t wall = static_cast<size_t>(-1);
    float time; // Seconds from the start of this update.
    size_t a, b; // Zero-based body indices, or wall for b.
    Vector2D positionA, positionB; // Centres at impact, or the point on the wall for B.
};

class PhysicsEngine {
public:
    PhysicsEngine();
    
    // Simulation control
    void update(float dt); // Unbounded world
    void update(float dt, float width, float height);
    const std::vector<Contact>& getContacts() const { return contacts; }
    // Continuous drift stops at the last resolved contact if another is needed.
    static constexpr size_t maxImpacts = 64;
    bool eventLimitReached = false;
    void reset();
    PhysicsEngine snapshot() const;
    
    // Object management
    void addObject(std::shared_ptr<PhysicsObject> object);
    void removeObject(size_t index);
    void clearObjects();
    std::vector<std::shared_ptr<PhysicsObject>>& getObjects() { return objects; }
    
    // Physics parameters
    void setGravity(const Vector2D& g) { gravity = g; }
    Vector2D getGravity() const { return gravity; }
    void setIntegrationMethod(IntegrationMethod method) { integrationMethod = method; }
    IntegrationMethod getIntegrationMethod() const { return integrationMethod; }
    
    // Force application
    void applyGravity();
    void applyFriction();
    void applyAirResistance(float coefficient);
    
    // Collision detection and response
    void handleCollisions();
    void handleBoundaryCollisions(float width, float height);
    
    // Gravitational zero is the bottom-left of the world.
    Vector2D energyReference{0, 720};
    // Energy tracking
    float getTotalKineticEnergy() const;
    float getTotalPotentialEnergy() const;
    float getTotalEnergy() const;
    
    // Settings
    bool gravityEnabled = true;
    bool collisionsEnabled = true;
    bool boundaryEnabled = true;
    bool continuous = true;
    float airResistanceCoefficient = 0.01f;
    
private:
    std::vector<std::shared_ptr<PhysicsObject>> objects;
    std::vector<Contact> contacts;
    Vector2D gravity;
    IntegrationMethod integrationMethod;

    void drift(float dt, float width, float height);
    void move(double dt, bool toImpact = false);
};

} // namespace Physica
