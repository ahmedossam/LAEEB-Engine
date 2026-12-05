#include "engine/simulation/ParticleSystem.hpp"
#include "engine/simulation/PyroSolver.hpp"
#include "engine/simulation/FluidSolver.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>

int main() {
    int failures = 0;
    auto check = [&](bool ok, const char* name) {
        std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
        failures += !ok;
    };
    using namespace engine::simulation;
    ParticleEmitter emitter;
    emitter.particlesPerSecond = 2;
    emitter.lifetime = 1;
    ParticleSystem particles(3);
    particles.emit(emitter, 0.25f);
    check(particles.size() == 0, "fractional emission waits for a whole particle");
    particles.emit(emitter, 0.25f);
    check(particles.size() == 1, "fractional emission accumulates");
    particles.emit(emitter, 10);
    check(particles.size() == 3, "capacity is respected");
    particles.simulate(0.5f);
    check(std::abs(particles.velocities()[0].y + 4.905f) < 0.001f, "particle gravity");
    particles.simulate(0.5f);
    check(particles.size() == 0, "expired particles removed");
    particles.emit(emitter, 0.25f);
    particles.clear();
    particles.emit(emitter, 0.25f);
    check(particles.size() == 0, "clear resets emission remainder");
    ParticleSystem empty(0);
    empty.emit(emitter, 10);
    empty.simulate(1);
    check(empty.size() == 0, "zero capacity is safe");
    PyroSolver pyro({8,8,8});
    pyro.inject({0.5f,0.5f,0.5f}, 0.2f, 1, 1000, 1, {});
    check(*std::max_element(pyro.density().begin(), pyro.density().end()) > 0, "pyro injection");
    for (int i = 0; i < 20; ++i) pyro.step(1.0f/60);
    check(std::all_of(pyro.density().begin(), pyro.density().end(), [](float v){return std::isfinite(v) && v >= 0;}), "pyro density remains finite and nonnegative");
    pyro.reset();
    check(std::all_of(pyro.density().begin(), pyro.density().end(), [](float v){return v == 0;}), "pyro reset");
    LAEEB::FluidParameters params;
    params.ResolutionX = params.ResolutionY = params.ResolutionZ = 8;
    LAEEB::FluidSolver fluid(params);
    fluid.AddDensity(3,3,3,10);
    fluid.AddDensity(100,100,100,50);
    auto before = fluid.GetDomain().GetDensity();
    check(std::accumulate(before.begin(), before.end(), 0.0f) == 10, "fluid out-of-bounds injection ignored");
    fluid.Step(0);
    check(fluid.GetDomain().GetDensity() == before, "zero timestep preserves fluid density");
    std::cout << "Failures: " << failures << '\n';
    return failures ? 1 : 0;
}
