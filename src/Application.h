#pragma once
#include "Experiment.h"
#include "Renderer.h"
#include <deque>
#include <optional>

namespace Physica {

class Application {
public:
    explicit Application(sf::RenderTarget& target);
    void run(sf::RenderWindow& window);
    void snapshot();

private:
    struct Energy { float kinetic, potential, total; };
    Renderer renderer;
    Scene scene = Scene::Sandbox;
    IntegrationMethod method = IntegrationMethod::Verlet;
    PhysicsEngine engine;
    bool paused = false;
    bool continuous = true;
    float accumulator = 0;
    unsigned ticks = 0, lastSample = 0;
    std::optional<size_t> selected;
    Vector2D launch;
    std::vector<Vector2D> preview;
    std::deque<Energy> history;
    std::deque<Vector2D> trail;

    void reset(Scene next);
    void tick();
    void record();
    void render();
    void key(sf::Keyboard::Key code);
    void press(Vector2D pos, sf::Mouse::Button button);
    void aim(Vector2D pos);
    void cancel();
};
} // namespace Physica
