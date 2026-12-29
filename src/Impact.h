#pragma once
#include "Experiment.h"

namespace Physica {

// A force-free, unbounded two-body trial. Inputs and outputs use SI units.
struct ImpactConfig {
    double speed = 24;
    double hz = 15;
    double mass = 1; // Body B. A is always 1 kg.
    double restitution = 1;
    double offset = 0; // Signed vertical location of A minus B
    bool valid() const;
};

struct ImpactBody {
    double x, y, vx, vy;
};

struct ImpactHit {
    double time, ax, ay, bx, by;
};

struct ImpactFrame {
    double time;
    ImpactBody a, b;
    double energy, momentum;
    std::vector<ImpactHit> hits;
};

std::vector<ImpactFrame> impactTrial(const ImpactConfig& config, bool continuous);

} // namespace Physica
