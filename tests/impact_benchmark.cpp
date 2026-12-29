#include "Experiment.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>

using namespace Physica;

namespace {
// Use double-precision (x,y) pairs for the reference calculations.
using Point = std::complex<double>;
constexpr double hz = 120;
constexpr double positionTolerance = 0.001; // px
constexpr double velocityTolerance = 0.05;  // px/s

Point read(Vector2D v) { return {v.x, v.y}; }
Vector2D input(Point p) { return {float(p.real()), float(p.imag())}; }

PhysicsObject& ball(PhysicsEngine& world, Point start, Point velocity,
                    float radius, float mass, float restitution) {
    auto body = std::make_shared<PhysicsObject>(input(start), mass);
    body->velocity = input(velocity);
    body->radius = radius;
    body->restitution = restitution;
    body->friction = 0;
    world.addObject(body);
    return *body;
}

PhysicsEngine setup(bool continuous) {
    PhysicsEngine world;
    world.gravityEnabled = false;
    world.airResistanceCoefficient = 0;
    world.continuous = continuous;
    return world;
}

double error(Point observed, Point expected) {
    double distance = std::abs(observed - expected);
    return std::isfinite(distance) ? distance : std::numeric_limits<double>::infinity();
}

struct Results {
    int cases = 0, noImpulse = 0, stillClosing = 0, falseImpulses = 0;
    int wrongCount = 0, wrongState = 0;
    double maxPosition = 0, maxVelocity = 0;

    void record(const PhysicsEngine& world, size_t expectedContacts,
                double position, double velocity) {
        ++cases;
        wrongCount += world.getContacts().size() != expectedContacts;
        wrongState += position > positionTolerance || velocity > velocityTolerance;
        maxPosition = std::max(maxPosition, position);
        maxVelocity = std::max(maxVelocity, velocity);
    }

    bool report(bool continuous, const char* family) const {
        std::cout << (continuous ? "continuous" : "discrete") << ',' << family << ','
                  << cases << ',' << noImpulse << ',' << stillClosing << ',' << falseImpulses
                  << ',' << wrongCount << ',' << wrongState
                  << ',' << maxPosition << ',' << maxVelocity << '\n';
        return !continuous || (cases && !wrongState && !wrongCount && !noImpulse &&
                               !stillClosing && !falseImpulses);
    }
};

struct Geometry {
    const char* name;
    Point offset; // B minus A at contact, or at closest approach for a near miss
    float radiusSum;
    bool fixed, miss;
};

void pairCase(Results& results, bool continuous, Geometry g, double travel,
              double phase, float massB, float restitution) {
    // Work backwards from a known contact at phase/120 s. Integer travel and
    // dyadic phases keep all starting positions exactly representable as floats.
    Point aHit{480, 360}, bHit = aHit + g.offset;
    Point drift = g.fixed ? Point{} : Point{-travel / 4, travel / 8};
    Point va = (drift + travel) * hz, vb = drift * hz;
    auto world = setup(continuous);
    auto& a = ball(world, aHit - va * (phase / hz), va, 16, 1, 1);
    auto& b = ball(world, bHit - vb * (phase / hz), vb, g.radiusSum - 16, massB, restitution);
    b.isStatic = g.fixed;
    world.update(step);

    // Relative motion is horizontal. Reverse and scale its normal component
    // by restitution, sharing that change according to conservation of momentum.
    Point n = g.offset / double(g.radiusSum);
    Point change = g.miss ? Point{} : n * ((1 + restitution) * travel * hz * n.real());
    Point outB = g.fixed ? vb : vb + change / (1.0 + massB);
    Point outA = outB + (va - vb) - change;
    double remaining = step - phase / hz;
    double dv = std::max(error(read(a.velocity), outA), error(read(b.velocity), outB));
    double dx = std::max(error(read(a.position), aHit + outA * remaining),
                         error(read(b.position), bHit + outB * remaining));
    Point relative = read(b.velocity) - read(a.velocity);
    double separating = relative.real() * n.real() + relative.imag() * n.imag();
    // A pair can receive a late impulse yet still approach along the true normal.
    results.noImpulse += !g.miss && error(relative, vb - va) <= velocityTolerance;
    results.stillClosing += !g.miss && separating < -velocityTolerance;
    results.falseImpulses += g.miss && dv > velocityTolerance;
    results.record(world, g.miss ? 0 : 1, dx, dv);
}

void wallCase(Results& results, bool continuous, double phase, int sign, int count) {
    // In the unfolded rectangle, advance by count horizontal spans and
    // count-1 vertical spans. Each odd crossing count mirrors that coordinate.
    constexpr double radius = 16, spanX = 64, spanY = 96;
    double x = spanX * phase, y = spanY * (1 - phase);
    double vx = sign * count * spanX * hz, vy = (count - 1) * spanY * hz;
    auto world = setup(continuous);
    auto& body = ball(world, {radius + x, radius + y}, {vx, vy}, radius, 1, 1);
    world.update(step, spanX + 2 * radius, spanY + 2 * radius);
    bool odd = count % 2 != 0;
    Point velocity{odd ? -vx : vx, odd ? vy : -vy};
    Point position{radius + (odd ? spanX - x : x), radius + (odd ? y : spanY - y)};
    position += velocity * (step - 1.0 / hz);
    results.record(world, 2 * count - 1, error(read(body.position), position),
                   error(read(body.velocity), velocity));
}
} // namespace

int main() {
    std::cout << std::setprecision(8)
              << "mode,family,cases,missed_impulses,still_closing_pairs,false_impulses,"
                 "wrong_contact_count,wrong_final_state,max_position_error_px,max_velocity_error_px_s\n";
    const Geometry families[] = {
        {"head_on", {40, 0}, 40, false, false},
        {"oblique", {24, 32}, 40, false, false},
        {"grazing", {11, 60}, 61, false, false},
        {"static", {24, -32}, 40, true, false},
        {"near_miss", {0, 40 + 1.0 / 64}, 40, false, true},
    };
    bool ok = true;
    for (bool continuous : {false, true}) {
        for (auto g : families) {
            Results pairs;
            for (int i = 1; i < 32; i += 2)
                for (int travel = 4; travel <= 512; travel *= 2)
                    for (float mass : {0.25f, 1.0f, 4.0f})
                        for (float e : {0.0f, 0.5f, 1.0f}) {
                            if ((g.fixed || g.miss) && mass != 1) continue;
                            if (g.miss && e != 1) continue;
                            pairCase(pairs, continuous, g, travel, i / 32.0, mass, e);
                        }
            ok &= pairs.report(continuous, g.name);
        }
        Results walls;
        for (int i = 1; i < 32; i += 2)
            for (int sign : {-1, 1})
                for (int count = 2; count <= 5; ++count)
                    wallCase(walls, continuous, i / 32.0, sign, count);
        ok &= walls.report(continuous, "multi_wall");
    }
    return ok ? 0 : 1;
}
