#include "Impact.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

using namespace Physica;

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void trial(const ImpactConfig& c) {
    const auto frames = impactTrial(c, true);
    const auto& last = frames.back();
    const double m = c.mass;
    const double s = c.speed;
    const double ny = -c.offset / .4;
    const double nx = c.offset < .4 ? std::sqrt(1 - ny * ny) : 0;
    const double impact = (4.8 - .4 * nx) / (2 * s);
    const double impulse = (1 + c.restitution) * (2 * s * nx) / (1 + 1 / m);
    const auto x = impulse * nx, y = impulse * ny;
    const double left = last.time - impact;
    auto near = [&](double value, double expected, double tolerance) {
        if (!(std::abs(value - expected) <= tolerance)) {
            std::cerr << "speed " << s << ", hz " << c.hz << ", offset " << c.offset
                      << ", mass " << m << ", restitution " << c.restitution
                      << ", expected " << expected << ", got " << value << '\n';
            throw std::runtime_error("Trial disagrees with analytic solution");
        }
    };

    int count = 0;
    for (const auto& f : frames) {
        near(f.momentum, (1-m)*s, .00005);
        for (const auto& hit : f.hits) {
            ++count;
            near(hit.time, impact, .00001);
            near(std::hypot(hit.bx-hit.ax, hit.by-hit.ay), .4, .00001);
        }
    }
    near(count, nx > 0 ? 1 : 0, 0);
    near(last.a.vx, s-x, .001);
    near(last.a.vy, -y, .001);
    near(last.b.vx, -s+x/m, .001);
    near(last.b.vy, y/m, .001);
    near(last.a.x, 2.4+s*last.time-left*x, .0002);
    near(last.a.y, .5*c.offset-left*y, .0002);
    near(last.b.x, 7.2-s*last.time+left*x/m, .0002);
    near(last.b.y, -.5*c.offset+left*y/m, .0002);
}
} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--all") {
        // Every combination reachable through the five lab controls.
        int passed = 0;
        for (double hz : {15, 30, 60, 120, 240})
            for (int s = 6; s <= 48; ++s)
                for (int m = 1; m <= 16; ++m)
                    for (int e = 0; e <= 20; ++e)
                        for (int y = 0; y <= 60; ++y) {
                            trial({double(s), hz, m / 4., e / 20., y / 100.});
                            ++passed;
                        }
        std::cout << passed << " continuous trials passed.\n";
        return 0;
    }
    if (argc != 1) return 2;
    const auto discrete = impactTrial({}, false);
    const auto swept = impactTrial({}, true);
    check(discrete.size() == 4 && swept.size() == 4, "Wrong default duration");
    check(discrete[2].a.x > discrete[2].b.x && swept[2].a.x < swept[2].b.x,
          "The default experiment must expose tunnelling");
    check(discrete[2].energy == 576 && swept[2].energy == 576, "Energy changed");
    for (double hz : {15, 30, 60, 120, 240})
        for (double speed : {6, 11, 24, 35, 48})
            for (double mass : {.25, 1., 2.75, 4.})
                for (double e : {0., .35, 1.})
                    for (double offset : {0., .03, .22, .39, .4, .41, .6})
                        trial({speed, hz, mass, e, offset});
}
