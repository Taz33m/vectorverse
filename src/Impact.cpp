#include "Impact.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Physica {

bool ImpactConfig::valid() const {
    return speed >= 6 && speed <= 48 &&
           (hz == 15 || hz == 30 || hz == 60 || hz == 120 || hz == 240) &&
           mass >= .25 && mass <= 4 &&
           restitution >= 0 && restitution <= 1 && offset >= 0 && offset <= .6;
}

std::vector<ImpactFrame> impactTrial(const ImpactConfig& c, bool continuous) {
    if (!c.valid()) throw std::invalid_argument("Invalid impact trial parameters");
    auto engine = experiment(Scene::Collision, IntegrationMethod::Verlet);
    engine.continuous = continuous;
    engine.boundaryEnabled = false;
    auto& a = *engine.getObjects()[0];
    auto& b = *engine.getObjects()[1];
    a.radius = b.radius = 20;
    a.position = {240, static_cast<float>(-c.offset * 50)};
    b.position = {720, static_cast<float>(c.offset * 50)};
    a.velocity = {static_cast<float>(c.speed * pixelsPerMetre), 0};
    b.velocity = a.velocity * -1;
    b.mass = static_cast<float>(c.mass);
    a.restitution = b.restitution = static_cast<float>(c.restitution);

    auto sample = [](const PhysicsObject& body) -> ImpactBody {
        return {body.position.x / pixelsPerMetre, -body.position.y / pixelsPerMetre,
                body.velocity.x / pixelsPerMetre, -body.velocity.y / pixelsPerMetre};
    };
    // Stop at the first sample at or beyond the unimpeded crossing time.
    const auto steps = static_cast<int>(std::ceil(4.8 * c.hz / c.speed));
    std::vector<ImpactFrame> frames;
    frames.reserve(steps + 1);
    for (int i = 0; i <= steps; ++i) {
        if (i) engine.update(static_cast<float>(1 / c.hz));
        if (engine.eventLimitReached) throw std::runtime_error("Contact budget exhausted");
        const double px = a.velocity.x * a.mass + b.velocity.x * b.mass;
        ImpactFrame frame{i / c.hz, sample(a), sample(b), engine.getTotalEnergy() / joule,
                          px / pixelsPerMetre, {}};
        for (const Contact& hit : engine.getContacts()) {
            const double time = std::min(frame.time, (i - 1) / c.hz + hit.time);
            frame.hits.push_back({time, hit.positionA.x / pixelsPerMetre,
                                  -hit.positionA.y / pixelsPerMetre,
                                  hit.positionB.x / pixelsPerMetre,
                                  -hit.positionB.y / pixelsPerMetre});
        }
        frames.push_back(std::move(frame));
    }
    return frames;
}
} // namespace Physica
