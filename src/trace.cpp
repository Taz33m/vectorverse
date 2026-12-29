#include "Impact.h"
#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace Physica;

namespace {
constexpr const char* header = "time_s,body,x_m,y_m,vx_m_s,vy_m_s,kinetic_J,potential_J,total_J";

int usage() {
    std::cerr << "Usage: trace [sandbox|projectile|collision|spring] [euler|semi|verlet] [continuous|discrete]\n"
              << "       trace impact [continuous|discrete] [--speed 6..48] [--hz 15|30|60|120|240]\n"
              << "                    [--mass 0.25..4] [--restitution 0..1] [--offset 0..0.6]\n";
    return 2;
}

int impact(int argc, char** argv) {
    ImpactConfig c;
    int i = 2;
    const bool discrete = i < argc && std::string_view(argv[i]) == "discrete";
    if (discrete || (i < argc && std::string_view(argv[i]) == "continuous")) ++i;
    for (; i < argc; i += 2) {
        if (i + 1 == argc) return usage();
        std::string_view key = argv[i];
        char* end = nullptr;
        double value = std::strtod(argv[i + 1], &end);
        if (end == argv[i + 1] || *end) return usage();
        if (key == "--hz") c.hz = value;
        else if (key == "--mass") c.mass = value;
        else if (key == "--speed") c.speed = value;
        else if (key == "--offset") c.offset = value;
        else if (key == "--restitution") c.restitution = value;
        else return usage();
    }
    if (!c.valid()) return usage();
    const auto frames = impactTrial(c, !discrete);
    std::cout << header << ",mode,momentum_x_kg_m_s,contacts,first_contact_s\n"
              << std::fixed << std::setprecision(9);
    for (const auto& frame : frames) {
        int id = 0;
        for (const auto& body : {frame.a, frame.b}) {
            std::cout << frame.time << ',' << ++id << ',' << body.x << ',' << body.y << ','
                      << body.vx << ',' << body.vy << ',' << frame.energy << ",0,"
                      << frame.energy << (discrete ? ",discrete," : ",continuous,")
                      << frame.momentum << ',' << frame.hits.size() << ',';
            if (!frame.hits.empty()) std::cout << frame.hits.front().time;
            std::cout << '\n';
        }
    }
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string_view(argv[1]) == "impact") return impact(argc, argv);
    auto scene = std::find(scenes.begin(), scenes.end(), argc > 1 ? argv[1] : "projectile");
    auto method = std::find(methods.begin(), methods.end(), argc > 2 ? argv[2] : "verlet");
    std::string_view mode = argc > 3 ? argv[3] : "continuous";
    if (argc > 4 || scene == scenes.end() || method == methods.end()
        || (mode != "continuous" && mode != "discrete")) return usage();
    auto engine = experiment(static_cast<Scene>(scene - scenes.begin()),
                             static_cast<IntegrationMethod>(method - methods.begin()));
    engine.continuous = mode == "continuous";
    std::cout << header << '\n' << std::fixed << std::setprecision(6);
    for (int i = 0; i <= 600; ++i) {
        if (i) advance(engine);
        if (engine.eventLimitReached) {
            std::cerr << "Impact limit reached on step " << i << '\n';
            return 1;
        }
        size_t id = 0;
        for (const auto& body : engine.getObjects()) {
            std::cout << i * step << ',' << ++id << ',' << body->position.x / pixelsPerMetre
                      << ',' << (height - body->position.y) / pixelsPerMetre << ','
                      << body->velocity.x / pixelsPerMetre << ',' << -body->velocity.y / pixelsPerMetre
                      << ',' << engine.getTotalKineticEnergy() / joule << ','
                      << engine.getTotalPotentialEnergy() / joule << ','
                      << engine.getTotalEnergy() / joule << '\n';
        }
    }
}
