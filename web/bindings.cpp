#include "Impact.h"
#include <emscripten/bind.h>

using namespace Physica;
using namespace emscripten;

namespace {
val simulate(const ImpactConfig& config, bool continuous) {
    const auto trial = impactTrial(config, continuous);
    auto result = val::object();
    auto frames = val::array();
    for (const auto& f : trial) {
        auto frame = val::object();
        frame.set("time", f.time);
        frame.set("a", f.a);
        frame.set("b", f.b);
        frame.set("energy", f.energy);
        frame.set("momentum", f.momentum);
        frame.set("hits", val::array(f.hits.begin(), f.hits.end()));
        frames.call<void>("push", frame);
    }
    result.set("frames", frames);
    result.set("duration", trial.back().time);
    return result;
}
}

EMSCRIPTEN_BINDINGS(vectorverse) {
    value_object<ImpactConfig>("Config")
        .field("speed", &ImpactConfig::speed).field("hz", &ImpactConfig::hz)
        .field("mass", &ImpactConfig::mass).field("offset", &ImpactConfig::offset)
        .field("restitution", &ImpactConfig::restitution);
    value_object<ImpactBody>("Body")
        .field("x", &ImpactBody::x).field("y", &ImpactBody::y)
        .field("vx", &ImpactBody::vx).field("vy", &ImpactBody::vy);
    value_object<ImpactHit>("Hit")
        .field("time", &ImpactHit::time)
        .field("ax", &ImpactHit::ax).field("ay", &ImpactHit::ay)
        .field("bx", &ImpactHit::bx).field("by", &ImpactHit::by);
    function("simulate", &simulate);
}
