#include "Application.h"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace Physica {
namespace {
std::string number(float value) {
    std::ostringstream stream;
    stream << std::fixed << std::setprecision(2) << value;
    return stream.str();
}
Vector2D point(sf::Vector2i p) {
    return {static_cast<float>(p.x), static_cast<float>(p.y)};
}
}
Application::Application(sf::RenderTarget& target) : renderer(target) {
    reset(scene);
}

void Application::run(sf::RenderWindow& window) {
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    sf::Clock clock;
    while (window.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), 0.1f);
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                return;
            }
            if (event->is<sf::Event::FocusLost>()) cancel();
            if (auto down = event->getIf<sf::Event::MouseButtonPressed>())
                press(point(down->position), down->button);
            if (auto move = event->getIf<sf::Event::MouseMoved>())
                aim(point(move->position));
            if (auto up = event->getIf<sf::Event::MouseButtonReleased>()) {
                if (selected && up->button == sf::Mouse::Button::Right) {
                    aim(point(up->position));
                    engine.getObjects()[*selected]->velocity = launch;
                    record();
                    cancel();
                }
            }
            if (auto pressed = event->getIf<sf::Event::KeyPressed>()) key(pressed->code);
        }
        if (!paused && !selected) {
            accumulator += dt;
            while (accumulator >= step && !paused) {
                tick();
                accumulator -= step;
            }
        }
        render();
        window.display();
    }
}

void Application::snapshot() {
    reset(Scene::Projectile);
    for (int i = 0; i < 210; ++i) tick();
    paused = true;
    render();
}

void Application::reset(Scene next) {
    cancel();
    scene = next;
    engine = experiment(scene, method);
    engine.continuous = continuous;
    accumulator = 0;
    ticks = 0;
    history.clear();
    trail.clear();
    record();
}

void Application::tick() {
    advance(engine);
    if (engine.eventLimitReached) paused = true;
    ++ticks;
    record();
}

void Application::record() {
    const float k = engine.getTotalKineticEnergy() / joule;
    const float p = engine.getTotalPotentialEnergy() / joule;
    if (!history.empty() && lastSample == ticks) {
        history.pop_back();
        if (!trail.empty()) trail.pop_back();
    }
    lastSample = ticks;
    history.push_back({k, p, k + p});
    if (history.size() > 601) history.pop_front();
    if (!engine.getObjects().empty()) trail.push_back(engine.getObjects().front()->position);
    if (trail.size() > 301) trail.pop_front();
}

void Application::key(sf::Keyboard::Key code) {
    using K = sf::Keyboard::Key;
    switch (code) {
    case K::Num1: reset(Scene::Sandbox); break;
    case K::Num2: reset(Scene::Projectile); break;
    case K::Num3: reset(Scene::Collision); break;
    case K::Num4: reset(Scene::Spring); break;
    case K::R: reset(scene); break;
    case K::D: continuous = !continuous; reset(scene); break;
    case K::Space: paused = !paused; break;
    case K::S: if (paused && !selected) tick(); break;
    case K::C:
        cancel();
        engine.clearObjects();
        history.clear();
        trail.clear();
        ticks = 0;
        accumulator = 0;
        record();
        break;
    case K::I:
        method = static_cast<IntegrationMethod>((static_cast<int>(method) + 1) % methods.size());
        reset(scene);
        break;
    case K::G:
        cancel();
        engine.gravityEnabled = !engine.gravityEnabled;
        record();
        break;
    case K::V: renderer.showVelocityVectors = !renderer.showVelocityVectors; break;
    case K::F: renderer.showForceVectors = !renderer.showForceVectors; break;
    case K::Escape: cancel(); break;
    default: break;
    }
}

void Application::press(Vector2D pos, sf::Mouse::Button button) {
    if (selected || pos.x < 0 || pos.y < 0 || pos.x >= width || pos.y >= height) return;
    auto& bodies = engine.getObjects();
    if (button == sf::Mouse::Button::Left) {
        pos.x = std::clamp(pos.x, 20.f, width - 20);
        pos.y = std::clamp(pos.y, 20.f, height - 20);
        auto obj = std::make_shared<PhysicsObject>(pos, 1);
        if (scene != Scene::Sandbox) obj->friction = 0;
        if (scene == Scene::Collision) obj->restitution = 1;
        engine.addObject(obj);
        record();
    } else if (button == sf::Mouse::Button::Right) {
        for (size_t i = bodies.size(); i-- > 0;) {
            if (Vector2D::distance(pos, bodies[i]->position) <= bodies[i]->radius && !bodies[i]->isStatic) {
                selected = i;
                aim(pos);
                return;
            }
        }
    }
}

void Application::aim(Vector2D pos) {
    if (!selected) return;
    launch = (engine.getObjects()[*selected]->position - pos) * 3;
    preview = predict(engine, *selected, launch);
}

void Application::cancel() {
    selected.reset();
    preview.clear();
}

void Application::render() {
    auto& target = renderer.target();
    const sf::Color white(230, 238, 255), muted(157, 176, 202), mint(79, 226, 203), orange(255, 166, 99);
    auto box = [&](float x, float y, float w, float h, sf::Color color) {
        sf::RectangleShape rect({w,h});
        rect.setPosition({x,y});
        rect.setFillColor(color);
        target.draw(rect);
    };
    auto label = [&](float x, float y, std::string content, unsigned size, sf::Color color) {
        if (!renderer.typeface()) return;
        sf::Text text(*renderer.typeface(), content, size);
        text.setPosition({x,y});
        text.setFillColor(color);
        target.draw(text);
    };
    target.clear({13, 24, 42});
    renderer.renderGrid(pixelsPerMetre);
    renderer.renderTrajectory({trail.begin(), trail.end()});
    // Strobe marks every tenth of a second show the change in speed.
    for (size_t i = 0; i < trail.size(); ++i) {
        if ((ticks + 1 - trail.size() + i) % 12 == 0)
            box(trail[i].x - 2, trail[i].y - 2, 4, 4, mint);
    }
    if (scene == Scene::Projectile && !engine.getObjects().empty()) {
        const auto& body = *engine.getObjects().front();
        label(30, 27, "HEIGHT", 13, muted);
        label(30, 50, number((height-body.position.y) / pixelsPerMetre) + " m", 22, white);
        label(172, 27, "SPEED", 13, muted);
        label(172, 50, number(body.velocity.magnitude() / pixelsPerMetre) + " m/s", 22, white);
        label(330, 27, "TRAIL INTERVAL", 13, muted);
        label(330, 50, "0.10 s", 22, white);
    }
    for (auto& obj : engine.getObjects()) {
        if (obj->springConstant > 0) {
            sf::VertexArray coil(sf::PrimitiveType::LineStrip);
            auto delta = obj->position - obj->anchor;
            auto along = delta.normalized();
            Vector2D across(-along.y, along.x);
            for (int i = 0; i <= 24; ++i) {
                auto p = obj->anchor + delta * (i / 24.f) + across * (i == 0 || i == 24 ? 0.f : i%2 ? 8.f : -8.f);
                coil.append({{p.x, p.y}, orange});
            }
            target.draw(coil);
            box(obj->anchor.x-3, obj->anchor.y-3, 6, 6, white);
        }
    }
    renderer.render(engine.getObjects());
    if (selected) {
        auto start = engine.getObjects()[*selected]->position;
        renderer.drawArrow(start, start - launch / 3, orange);
        for (auto p : preview) box(p.x-2, p.y-2, 4, 4, orange);
    }
    box(width, 0, 320, height, {22, 37, 59});
    box(width, 0, 1, height, {46, 68, 91});
    const char* titles[] = {"Sandbox", "Projectile motion", "Elastic collision", "Spring oscillator"};
    const char* solver[] = {"Forward Euler", "Semi-implicit Euler", "Velocity Verlet"};
    label(988, 26, "V E C T O R V E R S E", 14, mint);
    label(988, 59, titles[static_cast<int>(scene)], 28, white);
    label(988, 106, engine.eventLimitReached ? "IMPACT LIMIT" : selected ? "AIMING" : paused ? "PAUSED" : "RUNNING", 14, orange);
    label(1160, 100, number(ticks * step) + " s", 21, white);
    label(988, 141, solver[static_cast<int>(method)], 16, muted);
    label(988, 168, engine.gravityEnabled ? "Gravity on" : "Gravity off", 16, muted);
    label(1160, 168, "Grid  1 m", 16, muted);
    box(988, 212, 264, 1, {57, 76, 100});
    label(988, 235, "ENERGY   /   J", 14, muted);
    label(1160, 235, "Last 5 s", 14, muted);
    const auto current = history.back();
    float peak = 1;
    for (auto sample : history) peak = std::max(peak, sample.total);
    for (int i = 0; i < 5; ++i) box(988, 284 + 28*i, 264, 1, {47, 64, 89});
    auto plot = [&](auto field, sf::Color color, float y, std::string name) {
        sf::VertexArray line(sf::PrimitiveType::LineStrip);
        float x = 1252 - 264.f * (history.size()-1) / 600;
        for (const auto& sample : history) {
            line.append({{x, 396 - (sample.*field) * 112 / peak}, color});
            x += 264.f / 600;
        }
        target.draw(line);
        box(988, y+8, 14, 3, color);
        label(1014, y, name, 16, color);
        label(1160, y, number(current.*field), 16, color);
    };
    plot(&Energy::kinetic, mint, 420, "Kinetic");
    plot(&Energy::potential, orange, 450, "Potential");
    plot(&Energy::total, white, 480, "Total");
    box(988, 525, 264, 1, {57, 76, 100});
    label(988, 547, "1-4   Scenes       I   Solver", 16, white);
    label(988, 575, "Space   Pause    S   Step", 16, white);
    label(988, 603, "G   Gravity          R   Reset", 16, white);
    label(988, 630, continuous ? "D   Contacts: continuous" : "D   Contacts: discrete", 15, mint);
    label(988, 655, "Click to add a ball", 15, muted);
    label(988, 676, "Right-drag a ball to launch", 15, muted);
}
} // namespace Physica
