#include "Experiment.h"
#include <algorithm>
#include <iomanip>
#include <iostream>

using namespace Physica;

int main(int argc, char** argv) {
    auto scene = std::find(scenes.begin(), scenes.end(), argc > 1 ? argv[1] : "projectile");
    auto method = std::find(methods.begin(), methods.end(), argc > 2 ? argv[2] : "verlet");
    if (argc > 3 || scene == scenes.end() || method == methods.end()) {
        std::cerr << "Usage: trace [sandbox|projectile|collision|spring] [euler|semi|verlet]\n";
        return 2;
    }
    auto engine = experiment(static_cast<Scene>(scene - scenes.begin()),
                             static_cast<IntegrationMethod>(method - methods.begin()));
    std::cout << "time_s,body,x_m,y_m,vx_m_s,vy_m_s,kinetic_J,potential_J,total_J\n"
              << std::fixed << std::setprecision(6);
    for (int i = 0; i <= 600; ++i) {
        if (i) advance(engine);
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
